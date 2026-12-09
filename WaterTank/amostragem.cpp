#include "amostragem.h"

// ----------- FUNCOES AUXILIARES ----------
// Mediana de 15 amostras: ignora picos isolados melhor que a media (RNF04)
float lerTensaoMediana(int pino) {
    const int AMOSTRAS = 15;
    int amostras[AMOSTRAS];

    for (int i = 0; i < AMOSTRAS; i++) {
        amostras[i] = analogReadMilliVolts(pino);
        delay(5);
    }

    // Ordenacao por insercao (vetor pequeno)
    for (int i = 1; i < AMOSTRAS; i++) {
        int chave = amostras[i];
        int j = i - 1;

        while (j >= 0 && amostras[j] > chave) {
            amostras[j + 1] = amostras[j];
            j--;
        }
        amostras[j + 1] = chave;
    }

    return amostras[AMOSTRAS / 2] / 1000.0;   // valor do meio, em volts
}
