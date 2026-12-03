#include "semafori.h"

// Initialize semaphore to 1 (i.e., "available")
int initSemAvailable(int semId, int semNum) {
	union semun arg;
	arg.val = 1;
	return semctl(semId, semNum, SETVAL, arg);
}


// Initialize semaphore to 0 (i.e., "in use")
int initSemInUse(int semId, int semNum) {
	union semun arg;
	arg.val = 0;
	return semctl(semId, semNum, SETVAL, arg);
}


// Reserve semaphore - decrement it by 1
int reserveSem(int semId, int semNum) {
	struct sembuf sops;
	sops.sem_num = semNum;
	sops.sem_op = -1;
	sops.sem_flg = 0;

	return semop(semId, &sops, 1);
}


// Release semaphore - increment it by 1
int releaseSem(int semId, int semNum) {
	struct sembuf sops;
	sops.sem_num = semNum;
	sops.sem_op = 1;
	sops.sem_flg = 0;
	return semop(semId, &sops, 1);
}

int reserveNoWait(int semId, int semNum) {
	struct sembuf sops;
	sops.sem_num = semNum;
	sops.sem_op = -1;
	sops.sem_flg = IPC_NOWAIT;

	return semop(semId, &sops, 1);
}

int waitSemForZero(int semid, int semNum){
	struct sembuf sops;
	sops.sem_num = semNum;
	sops.sem_op = 0;
	sops.sem_flg = 0;
	return semop(semid, &sops, 1);
}


int checkSemForZero(int semid, int semNum){
	struct sembuf sops;
	sops.sem_num = semNum;
	sops.sem_op = 0;
	sops.sem_flg = IPC_NOWAIT;
	return semop(semid, &sops, 1);
}


int reserveSemTimed(int semid, int semNum, struct timespec *waiting_time){
	struct sembuf sops;
	sops.sem_num = semNum;
	sops.sem_op = -1;
	sops.sem_flg = 0;
	return semtimedop(semid, &sops, 1, waiting_time);
}

int waitSemForZeroTimed(int semid, int semNum, struct timespec *waiting_time){
	struct sembuf sops;
	sops.sem_num = semNum;
	sops.sem_op = 0;
	sops.sem_flg = 0;
	return semtimedop(semid, &sops, 1, waiting_time);
}