#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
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
    int shmid = shmget(SHM_KEY, 2 * sizeof(int), 0666);
    if (shmid < 0) { perror("shmget"); exit(1); }

    int *shm = (int *)shmat(shmid, NULL, 0);
    if (shm == (int *)-1) { perror("shmat"); exit(1); }

    int semid = semget(SEM_KEY, 1, 0666);
    if (semid < 0) { perror("semget"); exit(1); }

    int counter = 0;
    while (1) {
        P(semid);

        if (shm[1] < 100) {
            V(semid);
            usleep(200000);
            continue;
        }

        if (shm[1] > 500) {
            V(semid);
            break;
        }

        int multiple = shm[0];
        if (counter % multiple == 0)
            printf("Proc2: Counter %d - %d is multiple of %d\n", counter, counter, multiple);
        else
            printf("Proc2: Counter %d\n", counter);

        counter--;
        V(semid);
        usleep(200000);
    }

    shmdt(shm);
    printf("Proc2 finished.\n");
    return 0;
}