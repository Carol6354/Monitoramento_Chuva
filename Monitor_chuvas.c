#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAM_LOCAL 40
#define CAPACIDADE_INICIAL 2
#define NOME_ARQUIVO "chuvas.txt"

enum NivelAlerta {
    NORMAL,
    ATENCAO,
    ALERTA,
    EMERGENCIA
};

struct Registro {
    char local[TAM_LOCAL];
    int dia;
    float chuva_mm;
    enum NivelAlerta nivel;
};

enum NivelAlerta classificar(float mm) {
    if (mm >= 100.0f) {
        return EMERGENCIA;
    }
    if (mm >= 60.0f) {
        return ALERTA;
    }
    if (mm >= 30.0f) {
        return ATENCAO;
    }
    return NORMAL;
}

const char *nome_nivel(enum NivelAlerta n) {
    switch (n) {
        case NORMAL:     return "NORMAL";
        case ATENCAO:    return "ATENCAO";
        case ALERTA:     return "ALERTA";
        case EMERGENCIA: return "EMERGENCIA";
    }
    return "DESCONHECIDO";
}

void calcular_estatisticas(const struct Registro *v, int n,
                           float *total, float *media,
                           float *maxima, int *indice_max) {
    int i;
    *total = 0.0f;
    *maxima = v[0].chuva_mm;
    *indice_max = 0;
    for (i = 0; i < n; i++) {
        *total += v[i].chuva_mm;
        if (v[i].chuva_mm > *maxima) {
            *maxima = v[i].chuva_mm;
            *indice_max = i;
        }
    }
    *media = *total / n;
}

int garantir_capacidade(struct Registro **v, int *capacidade, int quantidade) {
    struct Registro *novo;
    if (quantidade < *capacidade) {
        return 1;
    }

    novo = realloc(*v, (*capacidade * 2) * sizeof(struct Registro));
    if (novo == NULL) {
        return 0;
    }
    *v = novo;
    *capacidade = *capacidade * 2;
    return 1;
}

int salvar_arquivo(const struct Registro *v, int n) {
    int i;
    FILE *arq = fopen(NOME_ARQUIVO, "w");
    if (arq == NULL) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        fprintf(arq, "%s;%d;%.1f\n",
                v[i].local, v[i].dia, v[i].chuva_mm);
    }
    fclose(arq);
    return 1;
}

void criar_arquivo_inicial(void) {
    FILE *arq = fopen(NOME_ARQUIVO, "r");
    if (arq != NULL) {
        fclose(arq);
        return;
    }
    arq = fopen(NOME_ARQUIVO, "w");
    if (arq == NULL) {
        return;
    }
    fprintf(arq, "Zona Norte;3;25.5\n");
    fprintf(arq, "Centro;4;72.0\n");
    fprintf(arq, "Vila Beira Rio;5;130.4\n");
    fclose(arq);
}

int carregar_arquivo(struct Registro **v, int *capacidade) {
    int n = 0;
    char local[TAM_LOCAL];
    int dia;
    float mm;
    FILE *arq = fopen(NOME_ARQUIVO, "r");
    if (arq == NULL) {
        return -1;
    }

    while (fscanf(arq, " %39[^;];%d;%f", local, &dia, &mm) == 3) {
        if (!garantir_capacidade(v, capacidade, n)) {
            break;
        }
        strncpy((*v)[n].local, local, TAM_LOCAL - 1);
        (*v)[n].local[TAM_LOCAL - 1] = '\0';
        (*v)[n].dia = dia;
        (*v)[n].chuva_mm = mm;
        (*v)[n].nivel = classificar(mm);
        n++;
    }
    fclose(arq);
    return n;
}

void listar(const struct Registro *v, int n) {
    int i;
    if (n == 0) {
        printf("\nNenhum registro cadastrado.\n");
        return;
    }
    printf("\n%-3s %-20s %-4s %-10s %s\n", "No", "Local", "Dia", "Chuva(mm)", "Nivel");
    for (i = 0; i < n; i++) {
        printf("%-3d %-20s %-4d %-10.1f %s\n",
               i + 1, v[i].local, v[i].dia, v[i].chuva_mm, nome_nivel(v[i].nivel));
    }
}

void limpar_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

int main(void) {
    int capacidade = CAPACIDADE_INICIAL;
    int quantidade = 0;
    int opcao;
    struct Registro *registros;

    criar_arquivo_inicial();

    registros = malloc(capacidade * sizeof(struct Registro));
    if (registros == NULL) {
        printf("Erro: memoria insuficiente.\n");
        return 1;
    }

    printf("=== MONITORAMENTO DE CHUVAS E ALERTAS ===\n");

    do {
        printf("\n1 - Registrar medicao\n");
        printf("2 - Listar medicoes\n");
        printf("3 - Estatisticas e alertas\n");
        printf("4 - Salvar em arquivo\n");
        printf("5 - Carregar do arquivo\n");
        printf("0 - Sair\n");
        printf("Escolha: ");
        if (scanf("%d", &opcao) != 1) {
            limpar_buffer();
            opcao = -1;
        }

        switch (opcao) {
        case 1: {
            if (!garantir_capacidade(&registros, &capacidade, quantidade)) {
                printf("Erro: sem memoria para novo registro.\n");
                break;
            }
            struct Registro *r = &registros[quantidade];
            printf("Local: ");

            scanf(" %39[^\n]", r->local);
            printf("Dia (1-31): ");
            scanf("%d", &r->dia);
            printf("Chuva acumulada em 24h (mm): ");
            scanf("%f", &r->chuva_mm);
            if (r->dia < 1 || r->dia > 31 || r->chuva_mm < 0) {
                printf("Dados invalidos. Registro descartado.\n");
                break;
            }
            r->nivel = classificar(r->chuva_mm);
            quantidade++;
            printf("Registrado! Nivel de alerta: %s\n", nome_nivel(r->nivel));
            if (r->nivel >= ALERTA) {
                printf(">>> ATENCAO: risco de alagamento em %s! Acionar Defesa Civil (simulacao).\n", r->local);
            }
            break;
        }

        case 2:
            listar(registros, quantidade);
            break;

        case 3: {
            float total, media, maxima;
            int indice_max;
            int contagem[4] = {0, 0, 0, 0};
            int i;
            if (quantidade == 0) {
                printf("\nNenhum registro cadastrado.\n");
                break;
            }

            calcular_estatisticas(registros, quantidade, &total, &media, &maxima, &indice_max);
            for (i = 0; i < quantidade; i++) {
                contagem[registros[i].nivel]++;
            }
            printf("\n--- ESTATISTICAS ---\n");
            printf("Total de medicoes : %d\n", quantidade);
            printf("Chuva total       : %.1f mm\n", total);
            printf("Chuva media       : %.1f mm\n", media);
            printf("Maior chuva       : %.1f mm (%s, dia %d)\n",
                   maxima, registros[indice_max].local, registros[indice_max].dia);
            printf("Normal: %d | Atencao: %d | Alerta: %d | Emergencia: %d\n",
                   contagem[NORMAL], contagem[ATENCAO], contagem[ALERTA], contagem[EMERGENCIA]);
            if (contagem[EMERGENCIA] > 0) {
                printf("SITUACAO CRITICA: ha locais em EMERGENCIA. Priorizar evacuacao e abrigos.\n");
            } else if (contagem[ALERTA] > 0) {
                printf("Situacao de risco: monitorar pontos de alagamento.\n");
            } else {
                printf("Situacao sob controle.\n");
            }
            break;
        }

        case 4:
            if (quantidade == 0) {
                printf("\nNada para salvar.\n");
            } else if (salvar_arquivo(registros, quantidade)) {
                printf("\nDados salvos em %s\n", NOME_ARQUIVO);
            } else {
                printf("\nErro ao salvar o arquivo.\n");
            }
            break;

        case 5: {
            int lidos = carregar_arquivo(&registros, &capacidade);
            if (lidos < 0) {
                printf("\nArquivo %s nao encontrado (salve antes com a opcao 4).\n", NOME_ARQUIVO);
            } else {
                quantidade = lidos;
                printf("\n%d registro(s) carregado(s) de %s\n", lidos, NOME_ARQUIVO);
            }
            break;
        }

        case 0:
            printf("\nEncerrando. Ate a proxima!\n");
            break;

        default:
            printf("\nOpcao invalida.\n");
        }
    } while (opcao != 0);

    free(registros);
    return 0;
}