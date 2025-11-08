#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/shm.h>
#include <sys/sem.h>

#define SHM_KEY 1234
#define SEM_KEY 5678

union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

void P(int semid) {
    struct sembuf p_op = {0, -1, 0};
    semop(semid, &p_op, 1);
}

void V(int semid) {
    struct sembuf v_op = {0, 1, 0};
    semop(semid, &v_op, 1);
}

int main() {
    int shmid = shmget(SHM_KEY, 2 * sizeof(int), IPC_CREAT | 0666);
    if (shmid < 0) { perror("shmget"); exit(1); }

    int *shm = (int *)shmat(shmid, NULL, 0);
    if (shm == (int *)-1) { perror("shmat"); exit(1); }

    shm[0] = 3;
    shm[1] = 0;

    int semid = semget(SEM_KEY, 1, IPC_CREAT | 0666);
    if (semid < 0) { perror("semget"); exit(1); }

    union semun sem_union;
    sem_union.val = 1;
    semctl(semid, 0, SETVAL, sem_union);

    pid_t pid = fork();

    if (pid < 0) {
        perror("fork"); exit(1);
    }

    if (pid == 0) {
        execl("./proc2", "proc2", NULL);
        perror("exec failed");
        exit(1);
    } else {
        int cycle = 0;

        wait(NULL);

        while (1) {
            P(semid);

            int multiple = shm[0];
            int counter = shm[1];

            if (counter > 500) {
                V(semid);
                break;
            }

            if (counter % multiple == 0)
                printf("Proc1: Cycle %d - %d is multiple of %d\n", cycle, counter, multiple);
            else
                printf("Proc1: Cycle %d\n", cycle);

            shm[1]++;

            V(semid);

            cycle++;
            usleep(200000);
        }

        shmdt(shm);
        shmctl(shmid, IPC_RMID, NULL);
        semctl(semid, 0, IPC_RMID);
        printf("Proc1 finished.\n");
    }
    return 0;
}