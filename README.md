# LPII-AtividadePratica2i

Aluno: Arthur Luiz Gomes da Silva

Matrícula: 20240037165

# Relatório Breve - Simulação de Pronto-Socorro Hospitalar (Exercício B)

**Disciplina:** LPII - Programação Concorrente (2026.1)
**Exercício:** B (Simulação de Pronto-Socorro)

---

### a) Possibilidade de espera, justificativa e análise de *starvation*

Sim, é mecanicamente possível. O código exige que a liberação do consultório (`sem_post`) seja executada antes da requisição do leito (`sem_wait`). Assim, quando um paciente de gravidade 5 é diagnosticado e encaminhado, ele libera imediatamente a vaga do consultório. Se os 2 leitos de internação já estiverem ocupados, ele entra em estado de bloqueio. Nesse exato instante, a vaga recém-liberada no consultório pode ser ocupada por um paciente de gravidade 1 que estava aguardando atendimento.

A classificação desse cenário como *starvation* (inanição) é tecnicamente incorreta. Inanição em sistemas operacionais ocorre quando há negação perpétua de acesso a um recurso. Como a simulação opera com um limite rígido de 10 pacientes por turno e o tempo de ocupação do leito é finito (proporcional à gravidade do ocupante), a *thread* do paciente grave inevitavelmente obterá o recurso. O cenário evidencia uma limitação de *design* arquitetural por utilizar escalonamento cego sem filas de prioridade clínica, mas não caracteriza inanição perpétua.

### b) Cálculo do *throughput* máximo para K=1 e TURNOS=1

Com $K=1$ (1 consultório) e $\\text{TURNOS}=1$, o processamento paralelo é eliminado e o sistema é forçado à serialização. A atribuição de gravidade na triagem obedece a uma distribuição aleatória de inteiros entre 1 e 5, resultando em um valor médio esperado de 3.

O tempo de atendimento no consultório é governado pela fórmula estrita de gravidade $\\times$ 100 milissegundos. Consequentemente, o tempo médio de serviço do consultório estabelece-se em 300 ms (0,3 segundos). O *throughput* máximo teórico é calculado pela inversa deste tempo de serviço:

$$Throughput = \\frac{1 \\text{ paciente}}{0,3 \\text{ segundos}} \\approx 3,33 \\text{ pacientes/segundo}$$

Esta métrica constitui o limite matemático absoluto do algoritmo. Em um ambiente de execução real, a vazão será invariavelmente inferior devido ao *overhead* gerado pelo núcleo do sistema operacional na troca de contexto das *threads* e à latência adicional imposta pelo bloqueio sequencial na aquisição do `mutex` do prontuário compartilhado.
