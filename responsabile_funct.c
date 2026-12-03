#include "responsabile.h"

int NR_DAY=0;
int semid_postazione[NOF_WORKER_ROLES];
int semid_tables, semid_inizializzazione, semid_shm;
int msqid_p,msqid_s,msqid_d_c,msqid_c;
int shmid;

volatile sig_atomic_t terminate_sim=0, end_day=0;


pid_t *workers_p=NULL;
pid_t *users_p=NULL;
pid_t *kids_p=NULL;

struct _data_simulation *data_simulation;

//creates worker that will distribute food (if it gets to work) in the station passed as argument; if error, it terminates simulation
void createWorkerStazioneCibo(enum _station op_role){

    printf("Responsabile: worker [pid %d] avra' il ruolo %d\n", getpid(), op_role);

    char nof_pause_string[MAX_LINEA];
    char length_break_string[MAX_LINEA];
    char n_nano_secs_string[MAX_LINEA];

    char op_role_string[MAX_LINEA];
    char avg_srvc_string[MAX_LINEA];   

    char erogaz_times_extrm_string[MAX_LINEA];
    char day_string[MAX_LINEA];
    
    sprintf(op_role_string,"op_role=%d",op_role);
    sprintf(avg_srvc_string,"AVG_SRVC=%d",cnf_values.AVG_SRVC[op_role]);
    sprintf(nof_pause_string,"NOF_PAUSE=%u",cnf_values.NOF_PAUSE);
    sprintf(length_break_string,"length_break=%u",cnf_values.length_break);
    sprintf(n_nano_secs_string,"N_NANO_SECS=%u",cnf_values.N_NANO_SECS);

    sprintf(erogaz_times_extrm_string,"EROGAZIONE_TIME_EXTREMES=%u",cnf_values.TIME_EXTREMES[op_role]);
    sprintf(day_string,"%d",NR_DAY);

    char *env_ar[]={nof_pause_string, length_break_string, n_nano_secs_string, op_role_string, avg_srvc_string, erogaz_times_extrm_string, NULL};

    execle("./operatore", "./operatore", day_string, NULL, env_ar);
    perror("Errore exec operatore\n");
    endOfSimulation();
    exit(EXIT_FAILURE);
}

//creates worker that will work as a cashier (if it gets to work); if error, it terminates simulation
void createCassiere(){

    printf("Responsabile: worker [pid %d]: avra' il ruolo %d\n", getpid(), C);

    char nof_pause_string[MAX_LINEA];
    char length_break_string[MAX_LINEA];
    char n_nano_secs_string[MAX_LINEA];

    char op_role_string[MAX_LINEA];
    char avg_srvc_cassa_string[MAX_LINEA];
    
    char price_primi_string[MAX_LINEA];
    char price_secondi_string[MAX_LINEA];
    char price_coffee_string[MAX_LINEA];

    char price_p[MAX_LINEA];
    char price_s[MAX_LINEA];
    char price_coffee[MAX_LINEA];

    char erogaz_times_extrm_string[MAX_LINEA];
    char day_string[MAX_LINEA];

    sprintf(price_p, "PRICE_PRIMI=%.2f", cnf_values.PRICE[P]);
    sprintf(price_s, "PRICE_SECONDI=%.2f", cnf_values.PRICE[S]);
    sprintf(price_coffee, "PRICE_COFFEE=%.2f", cnf_values.PRICE[D_C]);

    sprintf(op_role_string,"op_role=%d",C);
    sprintf(avg_srvc_cassa_string,"AVG_SRVC=%d",cnf_values.AVG_SRVC[C]);
    sprintf(nof_pause_string,"NOF_PAUSE=%u",cnf_values.NOF_PAUSE);
    sprintf(length_break_string,"length_break=%u",cnf_values.length_break);
    sprintf(n_nano_secs_string,"N_NANO_SECS=%u",cnf_values.N_NANO_SECS);

    sprintf(erogaz_times_extrm_string,"EROGAZIONE_TIME_EXTREMES=%u",cnf_values.TIME_EXTREMES[C]);
    sprintf(day_string,"%d",NR_DAY);

    char *env_ar[]={nof_pause_string, length_break_string, n_nano_secs_string, op_role_string, avg_srvc_cassa_string, price_p, price_s, price_coffee, erogaz_times_extrm_string, NULL};

    execle("./operatore", "./operatore", day_string, NULL, env_ar);
    
    perror("Errore exec cassiere\n");
    endOfSimulation();
    exit(EXIT_FAILURE);
}

void createUser(){
    char n_nano_secs_string[MAX_LINEA];

    sprintf(n_nano_secs_string,"N_NANO_SECS=%u",cnf_values.N_NANO_SECS);

    char *env_ar[]={n_nano_secs_string, NULL};

    execle("./utente", "./utente", NULL, env_ar);
    perror("Errore exec user");
    exit(EXIT_FAILURE);
}


//resets value of sems in a set that represents a station in which a worker works
void resetSemWorkerStation(enum _station op_role, int limit_worker_breaks){
    int i=0, size;
    union semun arg;

    arg.val=cnf_values.NOF_SEATS[op_role];
    if( semctl(semid_postazione[op_role], ID_RACING, SETVAL, arg) == -1){ //racing posizione
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }

    arg.val=limit_worker_breaks;
    if( semctl(semid_postazione[op_role], ID_PAUSE, SETVAL, arg) == -1){ //sem breaks
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }

    if(op_role!=C){
        if( initSemAvailable(semid_postazione[op_role], ID_LEFTOVERS) == -1){ //first worker that can access this, updates the leftovers
            TEST_ERROR;
            endOfSimulation();
            exit(EXIT_FAILURE);
        }
        size=getSizeTipo(op_role);
        
        if(op_role==D_C){
            arg.val= cnf_values.NOF_USERS;
        } else arg.val = cnf_values.AVG_REFILL[op_role];
        
        for(i=0;i<size;i++){
            if( semctl(semid_postazione[op_role], NOF_SEM_PRE_PIATTI+i, SETVAL, arg) == -1){
                TEST_ERROR;
                endOfSimulation();
                exit(EXIT_FAILURE);
            }
        }
    }
}

//mette tutti i sem a 0 con setvalue, tranne il primo sem del set che viene messo al nr tot dei proc che crea il padre +1
void resetSem(enum _station role_max_avg){
    int i=0, size;
    union semun arg;
    int op_stazione[NOF_WORKER_ROLES];

    for(i=0;i<NOF_WORKER_ROLES;i++){
        op_stazione[i]= NR_WORKERS_IN_STATION(cnf_values.NOF_WORKERS,i);
        if(op_stazione[i]<0)
            op_stazione[i]=0;
    }
    op_stazione[role_max_avg]+=cnf_values.NOF_WORKERS/(NOF_WORKER_ROLES+1);


    arg.val=cnf_values.NOF_WORKERS+cnf_values.NOF_USERS+1+1; //-->1 e' il feeder, l'altro il responsabile stesso
    if( semctl(semid_inizializzazione, ID_READY, SETVAL, arg) == -1){
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }


    for(i=0;i<NOF_WORKER_ROLES;i++){
        resetSemWorkerStation(i, min(op_stazione[i], cnf_values.NOF_SEATS[i])-1); //limit_worker_breaks->//o nr seats, o nr workers per quella postazione, dipende da qual'e' il numero piu' piccolo
    }


    arg.val=cnf_values.NOF_SEATS[T];
    if( semctl(semid_tables, ID_EATING, SETVAL, arg) == -1){ //posso anche mettere ID_RACING, ma non lo sto passando all'user per ora
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }

    if( initSemInUse(semid_shm,ID_UPDATES_SHM) == -1){
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }
    arg.val=cnf_values.NOF_WORKERS;
    if( semctl(semid_shm,ID_CALCULATING, SETVAL, arg) == -1){
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }
    if( initSemAvailable(semid_shm,ID_RESET) == -1){
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }
    arg.val=cnf_values.NOF_WORKERS+cnf_values.NOF_USERS; //in realta' posso anche aspettare che finiscano solo gli worker, siccome essi non finiscono prima degli user
    if( semctl(semid_shm, ID_READER, SETVAL, arg) == -1){
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }
    arg.val=cnf_values.NOF_USERS;
    if( semctl(semid_shm, ID_W_T_USERS, SETVAL, arg) == -1){
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }
}


//feeds resources (plates in the first 2 stations) until the max value is reached
void feedResources(){
    int refilling=5, to_refill_p, to_refill_s;
    struct timespec duration;
    struct sembuf sops1[getSizeTipo(P)], sops2[getSizeTipo(S)];
    int i, sizep, sizes;

    printf("Feeder pid[%d]: inizia il suo lavoro\n", getpid());
    
    calculateTimespecVar(&duration, 10*cnf_values.N_NANO_SECS);

    sizep=getSizeTipo(P);
    printf("\t\t\tFeeder pid[%d]: sizep=%d\n", getpid(), sizep);
    sizes=getSizeTipo(S);
    printf("\t\t\tFeeder pid[%d]: sizes=%d\n", getpid(), sizes);

	to_refill_p = cnf_values.MAX_PORZIONI_PRIMI - cnf_values.AVG_REFILL[P];
	to_refill_s = cnf_values.MAX_PORZIONI_SECONDI - cnf_values.AVG_REFILL[S];
	
    for(i=0;i<sizep;i++){
        sops1[i].sem_num=NOF_SEM_PRE_PIATTI+i;
		sops1[i].sem_op=refilling;
		sops1[i].sem_flg=IPC_NOWAIT;
    }

    for(i=0;i<sizes;i++){
        sops2[i].sem_num=NOF_SEM_PRE_PIATTI+i;
        sops2[i].sem_op=refilling;
        sops2[i].sem_flg=IPC_NOWAIT;
    }


    printf("Feeder pid[%d] prima del while\n", getpid());
	while (to_refill_p>0 || to_refill_s>0){
		nanosleep(&duration, NULL);//every 10 min for now, aka 10*nanosec/NANOSECS_IN_SEC --> sarebbe 10^9 cioe quanti nanosec e' un sec
		
        if(to_refill_p>0){
            if(to_refill_p<refilling){
                for(i=0;i<sizep;i++)
                    sops1[i].sem_op=to_refill_p;
            }
            if( semop(semid_postazione[P], sops1, sizep) != -1){
                printf("Feeder pid[%d] feeds i primi di %d piatti con to_refill_rimasti %d\n",getpid(),refilling, to_refill_p);
            } else {
                if(terminate_sim==1){
                    TEST_ERROR;
                }
                exit(EXIT_SUCCESS);
            }
            to_refill_p-=refilling;
            printf("Feeder pid[%d]: to_refill_primi_rimasti %d\n",getpid(), to_refill_p);
        }


        if(to_refill_s>0){
            if(to_refill_s<refilling){
                for(i=0;i<sizes;i++)
                    sops2[i].sem_op=to_refill_s;
            }
            if( semop(semid_postazione[S], sops2, sizes) != -1){
                printf("Feeder pid[%d] feeds i secondi di %d piatti con to_refill_rimasti %d\n",getpid(),refilling, to_refill_s);
            } else {
                if(terminate_sim==1){
                    TEST_ERROR;
                }
                exit(EXIT_SUCCESS);
            }
            to_refill_s-=refilling;
            printf("Feeder pid[%d]: to_refill_secondi_rimasti %d\n",getpid(),to_refill_s);
        }

	}
    
}


//changing flag variable for the end of day to 1
void handleAlarm(int signal){
    end_day=1;
}

//changing flag variable for the end of the simulation to 1
void handleIntTermSignal(int signal){
	terminate_sim=1;
}


//sends to kids that are still alive SIGTERM -- indicating the end of the shift/day
void endOfDay(){
    blockSignal(SIGTERM, NULL);
    printf("Responsabile: Alarm triggerato, sono nel handler\n");

	for(int i=0;i<cnf_values.NOF_WORKERS+cnf_values.NOF_USERS+1;i++){  
        if(kill(kids_p[i],SIGTERM) == -1 && errno!=ESRCH){
            TEST_ERROR;
        } else{
            printf("Responsabile: Ho mandato SIGTERM a %d\n", kids_p[i]);
        }
	}
    printf("Responsabile: Dopo aver mandato a tutti i miei figli SIGTERM\n");
}


//always deleting IPCs and freeing allocated memory for menu when terminating simulation (if they exit/it's not null)
void endOfSimulation(){
    deleteIPC();
    freeMemory();
}



//changing handlers for SIGINT, SIGTERM, SIGALRM
void changeHandlers(){
    sigset_t  my_mask, my_mask1, my_mask2;
	struct sigaction sa, sa1, sa2;

    sa.sa_handler = handleIntTermSignal;
	sa.sa_flags = 0;
	sigemptyset(&my_mask);
	sa.sa_mask = my_mask;
	if(sigaction(SIGTERM, &sa, NULL) == -1) {
        perror("Cannot set a user-defined handler for SIGTERM");
        exit(EXIT_FAILURE);
    } else printf("Responsabile [pid %d]: ha cambiato handler SIGTERM con successo\n", getpid());

    sa1.sa_flags = 0;
	sigemptyset(&my_mask1);
	sa1.sa_mask = my_mask1;
    sa1.sa_handler = handleIntTermSignal; //posso cambiare il handler
    if(sigaction(SIGINT, &sa1, NULL) == -1) {
        perror("Cannot set a user-defined handler for signal SIGINT");
        exit(EXIT_FAILURE);
    } else printf("Responsabile ha cambiato handler SIGINT con successo\n");

    sa2.sa_flags = 0;
	sigemptyset(&my_mask2);
	sa2.sa_mask = my_mask2;
    sa2.sa_handler = handleAlarm; //posso cambiare il handler
    if(sigaction(SIGALRM, &sa2, NULL) == -1) {
        perror("Cannot set a user-defined handler for signal SIGALRM");
        exit(EXIT_FAILURE);
    } else printf("Responsabile ha cambiato handler SIGALRM con successo\n");
}


//deletes all IPC
void deleteIPC(){

    if( msgctl(msqid_p, IPC_RMID, NULL) == -1 && errno!=EINVAL && errno!=EINVAL){
        TEST_ERROR;
    }
    if( msgctl(msqid_s, IPC_RMID, NULL) == -1 && errno!=EINVAL){
        TEST_ERROR;
    }
    if( msgctl(msqid_d_c, IPC_RMID, NULL) == -1 && errno!=EINVAL){
        TEST_ERROR;
    }
    if( msgctl(msqid_c, IPC_RMID, NULL) == -1 && errno!=EINVAL){
        TEST_ERROR;
    }


    if( semctl(semid_postazione[P], 0, IPC_RMID,NULL) == -1 && errno!=EINVAL){
        TEST_ERROR;
    }
    if( semctl(semid_postazione[S], 0, IPC_RMID,NULL) == -1 && errno!=EINVAL){
        TEST_ERROR;
    }
    if( semctl(semid_postazione[D_C], 0, IPC_RMID,NULL) == -1 && errno!=EINVAL){
        TEST_ERROR;
    }
    if( semctl(semid_postazione[C], 0, IPC_RMID,NULL) == -1 && errno!=EINVAL){
        TEST_ERROR;
    }

    if( semctl(semid_tables, 0, IPC_RMID,NULL) == -1 && errno!=EINVAL){
        TEST_ERROR;
    }
    if( semctl(semid_inizializzazione, 0, IPC_RMID,NULL) == -1 && errno!=EINVAL){
        TEST_ERROR;
    }
    if (semctl(semid_shm, 0, IPC_RMID, NULL) == -1 && errno!=EINVAL){
        TEST_ERROR;
    }
    
    if(shmdt(data_simulation) == -1 && errno!=EINVAL){
        perror("shm detach");
    }
    if (shmctl(shmid, IPC_RMID, NULL) == -1 && errno!=EINVAL){
        perror("shmctl");
    }

}

//finds station with longest average service time
enum _station biggestValueIndex(){
    enum _station station=0;
    int i=0;

    while(i<NOF_WORKER_ROLES){
        if(cnf_values.AVG_SRVC[i]>=cnf_values.AVG_SRVC[station])
            station=i;
        i++;
    }

    printf("Il station con la avg srvc piu' grande e': %d\n", station);
    return station;
}

//calculates struct timespec's fields when given the total of nsecs it should express
void calculateTimespecVar(struct timespec *tempo, long long nsecs){
    tempo->tv_sec=nsecs / NANOSECS_IN_SEC;
    tempo->tv_nsec=nsecs % NANOSECS_IN_SEC;
}



//creates all the IPCs; if there are errorsm the simulation ends
void createIPCs(){
    if( (shmid=shmget(KEY_SHARED_DATA,sizeof(struct _data_simulation),IPC_CREAT|IPC_EXCL|0666)) == -1){
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }
    if( (data_simulation=(struct _data_simulation*)shmat(shmid,NULL,SHM_RDONLY)) == (void *) -1){
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }

    if( (semid_shm=semget(KEY_SEM_SHARED_MEMO, 5, 0666|IPC_CREAT|IPC_EXCL)) == -1){
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }


    //----------------------------

    if( (semid_inizializzazione=semget(KEY_SEM_INIZIALIZZAZIONE,1,IPC_CREAT|IPC_EXCL|0666)) == -1){
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    } else printf("semid_inizializzazione=%d nel responsabile\n",semid_inizializzazione);
    
    if( (semid_postazione[P]=semget(KEY_SEM_POSTAZIONE_P, 3+getSizeTipo(P), IPC_CREAT|IPC_EXCL|0666)) == -1){ //racing,pause,leftovers e poi i piatti
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }
    if( (semid_postazione[S]=semget(KEY_SEM_POSTAZIONE_S, 3+getSizeTipo(S), IPC_CREAT|IPC_EXCL|0666)) == -1){
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }
    if( (semid_postazione[D_C]=semget(KEY_SEM_POSTAZIONE_D_C, 3+getSizeTipo(D_C), IPC_CREAT|IPC_EXCL|0666)) == -1){
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }
    if( (semid_postazione[C]=semget(KEY_SEM_POSTAZIONE_CASSA, 2, IPC_CREAT|IPC_EXCL|0666)) == -1){
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }

    if( (semid_tables=semget(KEY_SEM_TABLE_SEATS, 1,  IPC_CREAT|IPC_EXCL|0666)) == -1){ 
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }


    if( (msqid_p=msgget(KEY_USERS_MQ_PRIMI,IPC_CREAT|IPC_EXCL|0666)) == -1){
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }
    if( (msqid_s=msgget(KEY_USERS_MQ_SECONDI,IPC_CREAT|IPC_EXCL|0666)) == -1){
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }
    if( (msqid_d_c=msgget(KEY_USERS_MQ_D_C,IPC_CREAT|IPC_EXCL|0666)) == -1){
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }
    if( (msqid_c=msgget(KEY_USERS_MQ_CASSA,IPC_CREAT|IPC_EXCL|0666)) == -1){
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    }

    printf("Responsabile: ho finito di creare tutte le mq e sem per la giornata %d\n", NR_DAY);
}


//blocks signal passed as argument; it can save the original signal mask through the second argument
void blockSignal(int signal, sigset_t *orig_mask){
    sigset_t mask;
    
    sigemptyset (&mask);
    sigaddset (&mask, signal);

    if (sigprocmask(SIG_BLOCK, &mask, orig_mask) == -1){
        printf("Responsabile: Errore Sigprocmask sigblock\n");
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    } else {
        printf("\tResponsabile [pid %d]: I blocked signal %d\n", getpid(), signal);
    }
}

//unblocks signal passed as argument
void unblockSignal(int signal){
    sigset_t mask;
    
    sigemptyset (&mask);
    sigaddset (&mask, signal);

    if (sigprocmask(SIG_UNBLOCK, &mask, NULL) == -1){
        printf("Responsabile: Errore Sigprocmask sigunblock\n");
        TEST_ERROR;
        endOfSimulation();
        exit(EXIT_FAILURE);
    } else {
        printf("\tResponsabile [pid %d]: I unblocked signal %d\n", getpid(), signal);
    }
}

//printf end of day data
void printEODData(){ 

    int i;

	printf("Giorno %d:\n\n",data_simulation->data_today.nr_day_simulation);

    printf("---------------------------------------------------------------------------------------------------------------------\n");
	
    printf("Nr. served users today: %d\n", data_simulation->data_today.served_users_today);
    printf("Nr. users NOT served today: %d\n", data_simulation->data_today.not_served_users_today);
    printf("\n");
    for(i=0;i<NOF_WORKER_ROLES-1;i++)
        printf("Nr. users served today in stazione %d: %d\n", i, data_simulation->data_today.served_users_tipo[i]);
    printf("\n");
    printf("Nr. users in attesa di un posto per sedersi e': %d\n", data_simulation->data_today.not_seated);

    printf("\n\n");

    printf("Nr. distributed plates today: %d\n", data_simulation->data_today.distributed_plates_today);
    for(i=0;i<NOF_WORKER_ROLES-1;i++)
        printf("Nr. distributed plates today in stazione %d: %d\n", i, data_simulation->data_today.distributed_tipo_today[i]);
    printf("\n");

    printf("Nr. leftover plates today: %d\n", data_simulation->data_today.leftover_plates_today);
    for(i=0;i<NOF_WORKER_ROLES-1;i++)
        printf("Nr. leftover plates today in stazione %d: %d\n", i, data_simulation->data_today.leftover_tipo_today[i]);
    printf("\n");

    printf("User waiting time today: %.2f\n", data_simulation->data_today.waiting_time_today);
    for(i=0;i<NOF_WORKER_ROLES+1;i++)
        printf("User waiting time today in stazione %d: %.2f\n", i, data_simulation->data_today.waiting_time_tipo[i]);
    printf("\n");

    printf("Total nr. breaks today: %d\n", data_simulation->data_today.breaks);
    printf("\n");

    printf("Average user waiting time today: %.2f\n", data_simulation->data_today.avg_user_waiting_time_today);
    for(i=0;i<NOF_WORKER_ROLES+1;i++)
        printf("Average user waiting time today in stazione %d: %.2f\n", i, data_simulation->data_today.avg_tipo_user_waiting_time_today[i]);
    printf("\n\n");
    
    printf("---------------------------------------------------------------------------------------------------------------------\n");
	printf("\n");

    printf("Nr. users served during simulation: %d\n", data_simulation->tot_served_users);
    printf("Nr. users NOT served during simulation: %d\n", data_simulation->tot_not_served_user);
    printf("\n");

    for(i=0;i<NOF_WORKER_ROLES-1;i++)
        printf("Served users during sim in stazione %d: %d\n", i, data_simulation->served_users_tipo[i]);

    printf("\n");

    printf("Average served users per day: %.2f\n", data_simulation->avg_served_users_per_day);
    printf("Average NOT served users per day: %.2f\n\n", data_simulation->avg_not_served_users_per_day);
    printf("\n");


    printf("Total distributed plates during sim: %d\n", data_simulation->tot_distributed_plates);
    for(i=0;i<NOF_WORKER_ROLES-1;i++)
        printf("Total distributed tipo during sim in stazione %d: %d\n", i, data_simulation->tot_distributed_tipo[i]);


    printf("Total leftovers during sim: %d\n", data_simulation->tot_leftovers);
    for(i=0;i<NOF_WORKER_ROLES-1;i++)
        printf("Total leftovers during sim in stazione %d: %d\n", i, data_simulation->tot_leftovers_tipo[i]);

    printf("Average distributed plates per day: %.2f\n", data_simulation->avg_distributed_plates_per_day);
    for(i=0;i<NOF_WORKER_ROLES-1;i++)
        printf("Average distributed in stazione %d per day: %.2f\n", i, data_simulation->avg_distributed_tipo_per_day[i]);
    
    printf("Average leftover plates per day: %.2f\n", data_simulation->avg_leftovers_per_day);
    for(i=0;i<NOF_WORKER_ROLES-1;i++)
        printf("Average leftovers in stazione %d per day: %.2f\n", i, data_simulation->avg_leftovers_tipo_per_day[i]);
    printf("\n\n");
    
    printf("Tot user waiting time in sim: %.2f\n", data_simulation->tot_waiting_time_sim);
    for(i=0;i<NOF_WORKER_ROLES+1;i++)
        printf("Tot user waiting time in sim in stazione %d: %.2f\n", i, data_simulation->tot_waiting_time_sim_tipo[i]);
    
        printf("Average user waiting time in sim: %.2f\n", data_simulation->avg_user_waiting_time_in_sim);
    for(i=0;i<NOF_WORKER_ROLES+1;i++)
        printf("Average user waiting time in sim in stazione %d: %.2f\n", i, data_simulation->avg_tipo_user_waiting_time_in_sim[i]);
    printf("\n");
    
    printf("\n\n");


    printf("Total nr. of active workers today: %d\n", data_simulation->nof_active_workers_today);
    printf("Total nr. of active workers during sim: %d\n\n", data_simulation->tot_active_workers_sim);

    printf("Tot nr. breaks sim: %.2f\n", data_simulation->tot_breaks_sim);
    printf("Average nr. breaks today per worker: %.2f\n\n", data_simulation->avg_breaks_today);

    printf("Total money made today: %.2f\n", data_simulation->money_today);
    printf("Total money made during sim: %.2f\n", data_simulation->tot_money_sim);
    printf("Average money made per day: %.2f\n\n", data_simulation->avg_money_per_day);

    
	printf("=====================================================================================================================\n");

}

