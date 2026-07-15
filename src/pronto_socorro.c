#define _XOPEN_SOURCE 600
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>

#define N_PACIENTES 10
#define TURNOS 3
#define K_CONSULTORIOS 3
#define LEITOS 2

typedef struct {
    int paciente_id;
    int turno;
    int gravidade;
    int tempo_atendimento;
    int internado;
} Prontuario;

Prontuario registros[100];
int n_registros = 0;

typedef struct {
    int pacientes_atendidos;
    int internacoes;
    double gravidade_media;
} EstatTurno;

EstatTurno stats[TURNOS];
const char* nomes_turno[] = {"Manha", "Tarde", "Noite"};

sem_t consultorio;
sem_t leitos;
pthread_barrier_t barreira;
pthread_mutex_t prontuario_mtx;

void* paciente(void* arg) {
    int id = *(int*)arg;
    unsigned int seed = id + time(NULL);

    for (int t = 0; t < TURNOS; t++) {
        int gravidade = 1 + rand_r(&seed) % 5;
        int tempo = gravidade * 100;

        sem_wait(&consultorio);
        printf("Paciente %d [%s]: gravidade %d, atendendo...\n", id, nomes_turno[t], gravidade);
        usleep(tempo * 1000);
        sem_post(&consultorio);

        int internado = (gravidade >= 4) ? 1 : 0;

        pthread_mutex_lock(&prontuario_mtx);
        registros[n_registros].paciente_id = id;
        registros[n_registros].turno = t;
        registros[n_registros].gravidade = gravidade;
        registros[n_registros].tempo_atendimento = tempo;
        registros[n_registros].internado = internado;
        n_registros++;
        pthread_mutex_unlock(&prontuario_mtx);

        if (internado) {
            printf("Paciente %d: gravidade %d - ENCAMINHADO para internação\n", id, gravidade);
            sem_wait(&leitos);
            printf("Paciente %d: INTERNADO (leito ocupado)\n", id);
            usleep(gravidade * 200000);
            sem_post(&leitos);
            printf("Paciente %d: ALTA do leito\n", id);
        }

        int ret = pthread_barrier_wait(&barreira);
        if (ret == PTHREAD_BARRIER_SERIAL_THREAD) {
            int atendidos = 0, int_turno = 0;
            double soma_gravidade = 0;
            for(int i = 0; i < n_registros; i++){
                if(registros[i].turno == t) {
                    atendidos++;
                    soma_gravidade += registros[i].gravidade;
                    if(registros[i].internado) int_turno++;
                }
            }
            stats[t].pacientes_atendidos = atendidos;
            stats[t].internacoes = int_turno;
            stats[t].gravidade_media = atendidos > 0 ? (soma_gravidade / atendidos) : 0;
        }
        pthread_barrier_wait(&barreira);
    }
    return NULL;
}

int main() {
    pthread_t threads[N_PACIENTES];
    int ids[N_PACIENTES];

    sem_init(&consultorio, 0, K_CONSULTORIOS);
    sem_init(&leitos, 0, LEITOS);
    pthread_barrier_init(&barreira, NULL, N_PACIENTES);
    pthread_mutex_init(&prontuario_mtx, NULL);

    for (int i = 0; i < N_PACIENTES; i++) {
        ids[i] = i + 1;
        pthread_create(&threads[i], NULL, paciente, &ids[i]);
    }

    for (int i = 0; i < N_PACIENTES; i++) {
        pthread_join(threads[i], NULL);
    }

    int total_internacoes = 0;
    int max_gravidade = 0, paciente_grave = 0;
    const char* turno_grave = "";

    for(int i = 0; i < n_registros; i++){
        if(registros[i].gravidade > max_gravidade) {
            max_gravidade = registros[i].gravidade;
            paciente_grave = registros[i].paciente_id;
            turno_grave = nomes_turno[registros[i].turno];
        }
    }

    printf("\n=== Relatório do Pronto-Socorro ===\n");
    printf("Total de atendimentos: %d\n", n_registros);
    printf("Por turno:\n");
    for (int t = 0; t < TURNOS; t++) {
        printf("%s: %d pacientes, %d internações, gravidade média %.1f\n", 
               nomes_turno[t], stats[t].pacientes_atendidos, stats[t].internacoes, stats[t].gravidade_media);
        total_internacoes += stats[t].internacoes;
    }
    printf("Total de internações: %d\n", total_internacoes);
    printf("Taxa de internação: %.1f%%\n", (float)total_internacoes / n_registros * 100);
    printf("Paciente mais grave: Paciente %d (gravidade %d no turno %s)\n", paciente_grave, max_gravidade, turno_grave);

    sem_destroy(&consultorio);
    sem_destroy(&leitos);
    pthread_barrier_destroy(&barreira);
    pthread_mutex_destroy(&prontuario_mtx);
    return 0;
}
