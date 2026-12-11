package com.example.watertank

import android.content.SharedPreferences
import androidx.activity.compose.BackHandler
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import java.text.SimpleDateFormat
import java.util.Calendar
import java.util.Date
import java.util.Locale

// Sem "total_litros", intervalos maiores que isso entre leituras são ignorados.
private const val INTERVALO_MAXIMO_MS = 30_000L

private fun chaveData(data: Calendar): String =
    SimpleDateFormat("yyyy-MM-dd", Locale.US).format(data.time)

// Guarda quantos litros foram consumidos em cada dia.
class RegistroConsumo(private val prefs: SharedPreferences) {

    private var ultimaLeituraMs: Long? = null

    // Chamar ao conectar, para não contar o tempo em que ficou desconectado.
    fun reiniciarIntervalo() {
        ultimaLeituraMs = null
    }

    fun registrar(
        vazaoLMin: Double?,
        totalLitros: Double?,
        relogioMs: Long,
        hoje: Calendar = Calendar.getInstance()
    ) {
        val anteriorMs = ultimaLeituraMs
        ultimaLeituraMs = if (vazaoLMin != null) relogioMs else null

        if (vazaoLMin == null && totalLitros == null) return

        val editor = prefs.edit()

        val litros = if (totalLitros != null) {
            // Melhor opção: o ESP32 envia o total acumulado.
            val anterior = prefs.getString("ultimo_total", null)?.toDoubleOrNull()
            editor.putString("ultimo_total", totalLitros.toString())

            when {
                anterior == null -> 0.0               // primeira leitura: só referência
                totalLitros >= anterior -> totalLitros - anterior
                else -> totalLitros                   // contador do ESP32 foi zerado
            }
        } else {
            // Alternativa: vazão (L/min) x tempo desde a leitura anterior.
            val intervalo = anteriorMs?.let { relogioMs - it } ?: 0L

            if (intervalo in 0..INTERVALO_MAXIMO_MS) {
                vazaoLMin!!.coerceAtLeast(0.0) * intervalo / 60_000.0
            } else {
                0.0
            }
        }

        val chave = "dia_" + chaveData(hoje)
        val acumulado = prefs.getString(chave, null)?.toDoubleOrNull() ?: 0.0

        editor.putString(chave, (acumulado + litros).toString()).apply()
    }

    // Mapa "2026-12-08" -> litros.
    fun porDia(): Map<String, Double> =
        prefs.all.entries
            .filter { it.key.startsWith("dia_") }
            .associate {
                it.key.removePrefix("dia_") to (it.value.toString().toDoubleOrNull() ?: 0.0)
            }

    fun litrosHoje(): Double? = porDia()[chaveData(Calendar.getInstance())]
}

data class ResumoMes(
    val litros: Double,
    // Todos os dias do mês até hoje (dias sem consumo valem 0), do mais recente ao mais antigo.
    val dias: List<Pair<String, Double>>
)

fun resumirMes(
    porDia: Map<String, Double>,
    hoje: Calendar = Calendar.getInstance()
): ResumoMes {
    val dataHoje = chaveData(hoje)
    val mesAtual = dataHoje.take(7)
    val diaHoje = hoje.get(Calendar.DAY_OF_MONTH)

    val dias = (diaHoje downTo 1).map { dia ->
        val chave = String.format(Locale.US, "%s-%02d", mesAtual, dia)
        chave to (porDia[chave] ?: 0.0)
    }

    val litros = dias.sumOf { it.second }

    return ResumoMes(litros = litros, dias = dias)
}

// Litros consumidos hoje (mesmo valor usado no Histórico).
fun consumoDeHoje(porDia: Map<String, Double>): Double =
    porDia[chaveData(Calendar.getInstance())] ?: 0.0

private val brasil = Locale("pt", "BR")

internal fun formatarLitros(litros: Double): String =
    String.format(brasil, if (litros < 100) "%,.2f L" else "%,.0f L", litros)

// Tarifa em R$ por m³ (1 m³ = 1000 litros).
private fun formatarCusto(litros: Double, tarifa: Double?): String =
    if (tarifa == null) "Defina a tarifa em Ajustes"
    else String.format(brasil, "R$ %,.2f", litros / 1000.0 * tarifa)

@Composable
fun HistoricoContent(
    porDia: Map<String, Double>,
    tarifaReferencia: String
) {
    var mostrandoMes by rememberSaveable { mutableStateOf(false) }

    val tarifa = tarifaReferencia.replace(',', '.').toDoubleOrNull()
    val resumo = resumirMes(porDia)

    if (mostrandoMes) {
        // O botão "voltar" do Android também fecha esta tela.
        BackHandler { mostrandoMes = false }

        MesContent(
            resumo = resumo,
            tarifa = tarifa,
            onVoltar = { mostrandoMes = false }
        )
    } else {
        val litrosHoje = resumo.dias.firstOrNull()?.second ?: 0.0

        PaginaBase(titulo = "Histórico") {

            CartaoConsumo(
                titulo = "CONSUMO DE HOJE",
                litros = litrosHoje,
                custo = formatarCusto(litrosHoje, tarifa)
            )

            Spacer(modifier = Modifier.height(12.dp))

            CartaoConsumo(
                titulo = "CONSUMO DO MÊS",
                litros = resumo.litros,
                custo = formatarCusto(resumo.litros, tarifa),
                rodape = "Toque para ver todos os dias  ›",
                onClick = { mostrandoMes = true }
            )

            Spacer(modifier = Modifier.height(12.dp))

            Text(
                text = "Estimativa simples (consumo x tarifa). A conta real pode incluir " +
                        "faixas de consumo, valor mínimo, esgoto e outras taxas.",
                color = Cinza,
                fontSize = 12.sp
            )
        }
    }
}

@Composable
private fun MesContent(
    resumo: ResumoMes,
    tarifa: Double?,
    onVoltar: () -> Unit
) {
    val nomeMes = SimpleDateFormat("MMMM 'de' yyyy", brasil)
        .format(Date())
        .replaceFirstChar { it.uppercase() }

    val maior = resumo.dias.maxOfOrNull { it.second }?.coerceAtLeast(0.01) ?: 1.0

    PaginaBase(titulo = nomeMes) {

        TextButton(onClick = onVoltar) {
            Text("‹  Voltar", color = Azul, fontWeight = FontWeight.SemiBold)
        }

        Spacer(modifier = Modifier.height(8.dp))

        CartaoConsumo(
            titulo = "CONSUMO DO MÊS",
            litros = resumo.litros,
            custo = formatarCusto(resumo.litros, tarifa)
        )

        Spacer(modifier = Modifier.height(12.dp))

        Text(
            text = "Valor estimado com o consumo dos dias que já ocorreram neste mês.",
            color = Cinza,
            fontSize = 12.sp
        )

        Spacer(modifier = Modifier.height(24.dp))

        Text(
            text = "Consumo por dia",
            fontSize = 20.sp,
            fontWeight = FontWeight.Bold,
            color = Texto
        )

        Spacer(modifier = Modifier.height(8.dp))

        resumo.dias.forEachIndexed { indice, (data, litros) ->
            Column(modifier = Modifier.padding(vertical = 8.dp)) {
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.SpaceBetween
                ) {
                    // "2026-12-08" -> "08/12"
                    val dia = "${data.substring(8, 10)}/${data.substring(5, 7)}"

                    Text(
                        text = if (indice == 0) "$dia  ·  Hoje" else dia,
                        color = Texto,
                        fontWeight = if (indice == 0) FontWeight.Bold else FontWeight.Normal
                    )
                    Text(
                        text = formatarLitros(litros),
                        color = if (litros > 0.0) Texto else Cinza
                    )
                }

                Spacer(modifier = Modifier.height(6.dp))

                LinearProgressIndicator(
                    progress = { (litros / maior).toFloat().coerceIn(0f, 1f) },
                    modifier = Modifier
                        .fillMaxWidth()
                        .height(6.dp),
                    color = Azul,
                    trackColor = Color(0xFFE3EDF7)
                )
            }
        }
    }
}

@Composable
private fun CartaoConsumo(
    titulo: String,
    litros: Double,
    custo: String,
    rodape: String? = null,
    onClick: (() -> Unit)? = null
) {
    val conteudo: @Composable ColumnScope.() -> Unit = {
        Column(modifier = Modifier.padding(16.dp)) {
            Text(titulo, color = Cinza, fontSize = 12.sp, fontWeight = FontWeight.Bold)
            Spacer(modifier = Modifier.height(6.dp))
            Text(formatarLitros(litros), color = Azul, fontSize = 28.sp, fontWeight = FontWeight.Bold)
            Text(custo, color = Texto, fontSize = 16.sp, fontWeight = FontWeight.SemiBold)

            if (rodape != null) {
                Spacer(modifier = Modifier.height(12.dp))
                Text(rodape, color = Azul, fontSize = 13.sp, fontWeight = FontWeight.SemiBold)
            }
        }
    }

    val cores = CardDefaults.cardColors(containerColor = Color.White)
    val forma = RoundedCornerShape(16.dp)
    val sombra = CardDefaults.cardElevation(2.dp)

    if (onClick != null) {
        Card(
            onClick = onClick,
            modifier = Modifier.fillMaxWidth(),
            shape = forma,
            colors = cores,
            elevation = sombra,
            content = conteudo
        )
    } else {
        Card(
            modifier = Modifier.fillMaxWidth(),
            shape = forma,
            colors = cores,
            elevation = sombra,
            content = conteudo
        )
    }
}