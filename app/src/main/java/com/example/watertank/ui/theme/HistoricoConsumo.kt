package com.example.watertank

import android.content.SharedPreferences
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.*
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import java.text.SimpleDateFormat
import java.util.Calendar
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
    val previsaoLitros: Double,
    val litrosMesAnterior: Double?,
    val dias: List<Pair<String, Double>>
)

fun resumirMes(
    porDia: Map<String, Double>,
    hoje: Calendar = Calendar.getInstance()
): ResumoMes {
    val dataHoje = chaveData(hoje)
    val mesAtual = dataHoje.take(7)

    val dias = porDia
        .filterKeys { it.startsWith(mesAtual) && it <= dataHoje }
        .toList()
        .sortedByDescending { it.first }

    val litros = dias.sumOf { it.second }

    // Média diária desde o primeiro registro do mês x total de dias do mês.
    val previsao = if (dias.isEmpty()) {
        0.0
    } else {
        val primeiroDia = dias.last().first.takeLast(2).toInt()
        val diasDecorridos = hoje.get(Calendar.DAY_OF_MONTH) - primeiroDia + 1
        litros / diasDecorridos * hoje.getActualMaximum(Calendar.DAY_OF_MONTH)
    }

    val anterior = (hoje.clone() as Calendar).apply {
        set(Calendar.DAY_OF_MONTH, 1)
        add(Calendar.MONTH, -1)
    }
    val mesAnterior = chaveData(anterior).take(7)
    val diasAnteriores = porDia.filterKeys { it.startsWith(mesAnterior) }

    return ResumoMes(
        litros = litros,
        previsaoLitros = previsao,
        litrosMesAnterior = if (diasAnteriores.isEmpty()) null else diasAnteriores.values.sum(),
        dias = dias
    )
}

private val brasil = Locale("pt", "BR")

private fun formatarLitros(litros: Double): String =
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
    val tarifa = tarifaReferencia.replace(',', '.').toDoubleOrNull()
    val resumo = resumirMes(porDia)

    PaginaBase(titulo = "Histórico") {

        if (resumo.dias.isEmpty()) {
            Text("Nenhum consumo registrado neste mês.", color = Cinza)
        } else {
            CartaoResumo(
                titulo = "CONSUMO DO MÊS",
                litros = resumo.litros,
                custo = formatarCusto(resumo.litros, tarifa)
            )

            Spacer(modifier = Modifier.height(12.dp))

            CartaoResumo(
                titulo = "PREVISÃO ATÉ O FIM DO MÊS",
                litros = resumo.previsaoLitros,
                custo = formatarCusto(resumo.previsaoLitros, tarifa)
            )
        }

        resumo.litrosMesAnterior?.let {
            Spacer(modifier = Modifier.height(12.dp))
            CartaoResumo(
                titulo = "MÊS ANTERIOR",
                litros = it,
                custo = formatarCusto(it, tarifa)
            )
        }

        Spacer(modifier = Modifier.height(8.dp))

        Text(
            text = "Estimativa simples (consumo x tarifa). A conta real pode incluir " +
                    "faixas de consumo, valor mínimo, esgoto e outras taxas.",
            color = Cinza,
            fontSize = 12.sp
        )

        if (resumo.dias.isNotEmpty()) {
            Spacer(modifier = Modifier.height(24.dp))

            Text(
                text = "Consumo por dia",
                fontSize = 20.sp,
                fontWeight = FontWeight.Bold,
                color = Texto
            )

            resumo.dias.forEach { (data, litros) ->
                Row(
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(vertical = 10.dp),
                    horizontalArrangement = Arrangement.SpaceBetween
                ) {
                    // "2026-12-08" -> "08/12"
                    Text("${data.substring(8, 10)}/${data.substring(5, 7)}", color = Texto)
                    Text(formatarLitros(litros), color = Texto)
                }
                HorizontalDivider()
            }
        }
    }
}

@Composable
private fun CartaoResumo(titulo: String, litros: Double, custo: String) {
    Card(
        modifier = Modifier.fillMaxWidth(),
        shape = RoundedCornerShape(16.dp),
        colors = CardDefaults.cardColors(containerColor = Color.White),
        elevation = CardDefaults.cardElevation(2.dp)
    ) {
        Column(modifier = Modifier.padding(16.dp)) {
            Text(titulo, color = Cinza, fontSize = 12.sp, fontWeight = FontWeight.Bold)
            Spacer(modifier = Modifier.height(6.dp))
            Text(formatarLitros(litros), color = Azul, fontSize = 28.sp, fontWeight = FontWeight.Bold)
            Text(custo, color = Texto, fontSize = 16.sp, fontWeight = FontWeight.SemiBold)
        }
    }
}