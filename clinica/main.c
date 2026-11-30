#include <stdio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_CLINICAS 50
#define MAX_CONSULTAS 500
#define ARQ_CLINNICAS "clinicas.dat"
#define ARQ_consultas "consultas.dat"

typedef struct {
int id;
char nome[50];
char especialidade[40];
char telefone[20];
int ativa;
} clinica;
typedef struct {
    int  id;
    int  idClinica;
    char paciente[50];
    char data[11];   /* dd/mm/aaaa */
    char hora[6];    /* hh:mm */
    int  ativa;      /* 1 = agendada, 0 = cancelada */
} Consulta;

static Clinica  clinicas[MAX_CLINICAS];
static Consulta consultas[MAX_CONSULTAS];
static int nClinicas = 0, nConsultas = 0;
static int proxIdClinica = 1, proxIdConsulta = 1;

/* ---------- Entrada de dados ---------- */

static void lerTexto(const char *msg, char *dest, size_t tam) {
    printf("%s", msg);
    if (fgets(dest, (int)tam, stdin) == NULL) { dest[0] = '\0'; return; }
    size_t len = strlen(dest);
    if (len > 0 && dest[len - 1] == '\n') dest[len - 1] = '\0';
    else { int c; while ((c = getchar()) != '\n' && c != EOF); } /* limpa excesso */
}

static int lerInt(const char *msg) {
    char buf[32];
    lerTexto(msg, buf, sizeof(buf));
    return atoi(buf);
}

static int dataValida(const char *s) {
    int d, m, a;
    if (strlen(s) != 10 || s[2] != '/' || s[5] != '/') return 0;
    if (sscanf(s, "%2d/%2d/%4d", &d, &m, &a) != 3) return 0;
    return d >= 1 && d <= 31 && m >= 1 && m <= 12 && a >= 2024 && a <= 2100;
}

static int horaValida(const char *s) {
    int h, mi;
    if (strlen(s) != 5 || s[2] != ':') return 0;
    if (sscanf(s, "%2d:%2d", &h, &mi) != 2) return 0;
    return h >= 0 && h <= 23 && mi >= 0 && mi <= 59;
}

/* ---------- Arquivos ---------- */

static void salvar(void) {
    FILE *f = fopen(ARQ_CLINICAS, "wb");
    if (f) { fwrite(&nClinicas, sizeof(int), 1, f);
             fwrite(clinicas, sizeof(Clinica), nClinicas, f); fclose(f); }
    f = fopen(ARQ_CONSULTAS, "wb");
    if (f) { fwrite(&nConsultas, sizeof(int), 1, f);
             fwrite(consultas, sizeof(Consulta), nConsultas, f); fclose(f); }
}

static void carregar(void) {
    int i;
    FILE *f = fopen(ARQ_CLINICAS, "rb");
    if (f) {
        if (fread(&nClinicas, sizeof(int), 1, f) == 1 && nClinicas >= 0 && nClinicas <= MAX_CLINICAS)
            fread(clinicas, sizeof(Clinica), nClinicas, f);
        else nClinicas = 0;
        fclose(f);
    }
    f = fopen(ARQ_CONSULTAS, "rb");
    if (f) {
        if (fread(&nConsultas, sizeof(int), 1, f) == 1 && nConsultas >= 0 && nConsultas <= MAX_CONSULTAS)
            fread(consultas, sizeof(Consulta), nConsultas, f);
        else nConsultas = 0;
        fclose(f);
    }
    for (i = 0; i < nClinicas; i++)
        if (clinicas[i].id >= proxIdClinica) proxIdClinica = clinicas[i].id + 1;
    for (i = 0; i < nConsultas; i++)
        if (consultas[i].id >= proxIdConsulta) proxIdConsulta = consultas[i].id + 1;
}

/* ---------- Buscas ---------- */

static int buscarClinica(int id) {
    for (int i = 0; i < nClinicas; i++)
        if (clinicas[i].id == id && clinicas[i].ativa) return i;
    return -1;
}

static int buscarConsulta(int id) {
    for (int i = 0; i < nConsultas; i++)
        if (consultas[i].id == id) return i;
    return -1;
}

static int clinicaTemConsultas(int idClinica) {
    for (int i = 0; i < nConsultas; i++)
        if (consultas[i].idClinica == idClinica && consultas[i].ativa) return 1;
    return 0;
}

static int horarioOcupado(int idClinica, const char *data, const char *hora) {
    for (int i = 0; i < nConsultas; i++)
        if (consultas[i].ativa && consultas[i].idClinica == idClinica &&
            strcmp(consultas[i].data, data) == 0 && strcmp(consultas[i].hora, hora) == 0)
            return 1;
    return 0;
}

/* ---------- Clinicas ---------- */

static void cadastrarClinica(void) {
    if (nClinicas >= MAX_CLINICAS) { printf("Limite de clinicas atingido!\n"); return; }
    Clinica c;
    memset(&c, 0, sizeof(c));
    lerTexto("Nome da clinica: ", c.nome, sizeof(c.nome));
    if (strlen(c.nome) == 0) { printf("Nome nao pode ser vazio.\n"); return; }
    lerTexto("Especialidade: ", c.especialidade, sizeof(c,especialidade));
    lerTexto("Telefone: ", c.telefone, sizeof(c.telefone));
    c.id = proxIdClinica++;
    c.ativa = 1;
    clinicas[nClinicas++] = c;
    salvar();
    printf("Clinica cadastrada com ID %d.\n", c.id);
}

static void listarClinicas(void) {
    int achou = 0;
    printf("\n%-4s %-30s %-20s %-15s\n", "ID", "Nome", "Especialidade", "Telefone");
    printf("------------------------------------------------------------------------\n");
    for (int i = 0; i < nClinicas; i++) {
        if (!clinicas[i].ativa) continue;
        printf("%-4d %-30s %-20s %-15s\n", clinicas[i].id, clinicas[i].nome,
               clinicas[i].especialidade, clinicas[i].telefone);
        achou = 1;
    }
    if (!achou) printf("Nenhuma clinica cadastrada.\n");
}

static void removerClinica(void) {
    listarClinicas();
    int id = lerInt("ID da clinica a remover: ");
    int i = buscarClinica(id);
    if (i < 0) { printf("Clinica nao encontrada.\n"); return; }
    if (clinicaTemConsultas(id)) {
        printf("Nao e possivel remover: existem consultas agendadas nessa clinica.\n");
        return;
    }
    clinicas[i].ativa = 0;
    salvar();
    printf("Clinica removida.\n");
}

/* ---------- Consultas ---------- */

static void agendarConsulta(void) {
    if (nConsultas >= MAX_CONSULTAS) { printf("Limite de consultas atingido!\n"); return; }
    listarClinicas();
    Consulta c;
    memset(&c, 0, sizeof(c));
    c.idClinica = lerInt("\nID da clinica: ");
    if (buscarClinica(c.idClinica) < 0) { printf("Clinica nao encontrada.\n"); return; }
    lerTexto("Nome do paciente: ", c.paciente, sizeof(c.paciente));
    if (strlen(c.paciente) == 0) { printf("Nome nao pode ser vazio.\n"); return; }
    lerTexto("Data (dd/mm/aaaa): ", c.data, sizeof(c.data));
    if (!dataValida(c.data)) { printf("Data invalida.\n"); return; }
    lerTexto("Hora (hh:mm): ", c.hora, sizeof(c.hora));
    if (!horaValida(c.hora)) { printf("Hora invalida.\n"); return; }
    if (horarioOcupado(c.idClinica, c.data, c.hora)) {
        printf("Ja existe consulta nessa clinica nesse dia e horario.\n");
        return;
    }
    c.id = proxIdConsulta++;
    c.ativa = 1;
    consultas[nConsultas++] = c;
    salvar();
    printf("Consulta agendada com ID %d.\n", c.id);
}

/* idClinica = 0 lista todas */
static void listarConsultas(int idClinica) {
    int achou = 0;
    printf("\n%-4s %-25s %-25s %-11s %-6s\n", "ID", "Paciente", "Clinica", "Data", "Hora");
    printf("------------------------------------------------------------------------------\n");
    for (int i = 0; i < nConsultas; i++) {
        if (!consultas[i].ativa) continue;
        if (idClinica != 0 && consultas[i].idClinica != idClinica) continue;
        const char *nomeClinica = "(removida)";
        for (int j = 0; j < nClinicas; j++)
            if (clinicas[j].id == consultas[i].idClinica) { nomeClinica = clinicas[j].nome; break; }
        printf("%-4d %-25s %-25s %-11s %-6s\n", consultas[i].id, consultas[i].paciente,
               nomeClinica, consultas[i].data, consultas[i].hora);
        achou = 1;
    }
    if (!achou) printf("Nenhuma consulta encontrada.\n");
}

static void consultasPorClinica(void) {
    listarClinicas();
    int id = lerInt("\nID da clinica: ");
    if (buscarClinica(id) < 0) { printf("Clinica nao encontrada.\n"); return; }
    listarConsultas(id);
}

static void buscarPorPaciente(void) {
    char nome[50];
    int achou = 0;
    lerTexto("Nome (ou parte) do paciente: ", nome, sizeof(nome));
    for (int i = 0; i < nConsultas; i++) {
        if (consultas[i].ativa && strstr(consultas[i].paciente, nome) != NULL) {
            printf("ID %d | %s | %s as %s | clinica %d\n", consultas[i].id,
                   consultas[i].paciente, consultas[i].data, consultas[i].hora,
                   consultas[i].idClinica);
            achou = 1;
        }
    }
    if (!achou) printf("Nenhuma consulta encontrada.\n");
}

static void cancelarConsulta(void) {
    listarConsultas(0);
    int id = lerInt("\nID da consulta a cancelar: ");
    int i = buscarConsulta(id);
    if (i < 0 || !consultas[i].ativa) { printf("Consulta nao encontrada.\n"); return; }
    consultas[i].ativa = 0;
    salvar();
    printf("Consulta cancelada.\n");
}

/* ---------- Menu ---------- */

int main(void) {
    int op;
    carregar();
    do {
        printf("\n===== CONTROLE DE CLINICAS E CONSULTAS =====\n");
        printf("1 - Cadastrar clinica\n");
        printf("2 - Listar clinicas\n");
        printf("3 - Remover clinica\n");
        printf("4 - Agendar consulta\n");
        printf("5 - Listar todas as consultas\n");
        printf("6 - Consultas por clinica\n");
        printf("7 - Buscar consulta por paciente\n");
        printf("8 - Cancelar consulta\n");
        printf("0 - Sair\n");
        op = lerInt("Opcao: ");
        switch (op) {
            case 1: cadastrarClinica();   break;
            case 2: listarClinicas();     break;
            case 3: removerClinica();     break;
            case 4: agendarConsulta();    break;
            case 5: listarConsultas(0);   break;
            case 6: consultasPorClinica(); break;
            case 7: buscarPorPaciente();  break;
            case 8: cancelarConsulta();   break;
            case 0: printf("Saindo...\n"); break;
            default: printf("Opcao invalida!\n");
        }
    } while (op != 0);
    return 0;
}
