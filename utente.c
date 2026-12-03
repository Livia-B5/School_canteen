//main utente
#include "utente.h"

int main(int argc, char *argv[]){

    long long t_erogazione=0;
    struct timespec t_start, t_end;

    struct sigaction sa,sa1;
    int size_tipo_piatti;
    int msqid_p,msqid_s,msqid_cassa, msqid_d_c, availability_mq=0;
    int semid_tables;
    sigset_t  my_mask;

    sigset_t orig_mask;
    sigset_t mask, mask1;
    struct sigaction act;
    
    struct timespec now;
    
    if(clock_gettime(CLOCK_REALTIME ,&now) == -1){
        TEST_ERROR;
        endOfDay();
    }
    srand(now.tv_nsec);


    blockSignal(SIGINT, NULL);
    
    sa.sa_handler = sigTermHandler;
	sa.sa_flags = 0; 	/* No special behaviour */
	sigemptyset(&my_mask);
	sa.sa_mask = my_mask;
	if (sigaction(SIGTERM, &sa, NULL) == -1) {
        fprintf(stderr,"Cannot set a user-defined handler for SIGTERM\n");
    }

    readEnvironment();

    if( (semid_inizializzazione=semget(KEY_SEM_INIZIALIZZAZIONE, 0, 0)) == -1){
        if(terminate_p==1){
            exit(EXIT_SUCCESS);
        }
        TEST_ERROR;
        exit(EXIT_FAILURE);
    }

    if( (semid_tables=semget(KEY_SEM_TABLE_SEATS, 0, 0)) == -1){
        if(terminate_p!=1){
            TEST_ERROR;
        }
        endOfDay();
    }

    if( (semid_shm=semget(KEY_SEM_SHARED_MEMO, 0, 0)) == -1){
        if(terminate_p!=1){
            TEST_ERROR;
        }
        endOfDay();
    }

    if( (shmid=shmget(KEY_SHARED_DATA,sizeof(struct _data_simulation),0)) == -1){
        if(terminate_p!=1){
            TEST_ERROR;
        }
        endOfDay();
    }

    if( (data_simulation=(struct _data_simulation *)shmat(shmid, NULL, 0)) == (void *) -1){
        if(terminate_p!=1){
            TEST_ERROR;
        }
        endOfDay();
    }

    

    if(terminate_p==1 || reserveSem(semid_inizializzazione, ID_READY) == -1){
        if(terminate_p!=1){
            TEST_ERROR;
        }
        endOfDay();
    }
    
    printf("\t\tUser [pid %d]: initializing done, waiting for all processes to be ready\n", getpid());

    if(terminate_p==1 ||  waitSemForZero(semid_inizializzazione, ID_READY) == -1){
        if(terminate_p!=1){
            TEST_ERROR;
        }
        endOfDay();
    }

    //sceglie se mangiare o andarsene via
    if( eat_or_leave() == 0){
        printf("\t\tUser [pid %d]: decided NOT to eat\n", getpid());
        endOfDay();
    } else if(terminate_p==1){
        endOfDay();
    }

    if( (msqid_p=msgget(KEY_USERS_MQ_PRIMI, 0)) == -1){
        if(terminate_p!=1){
            TEST_ERROR;
        }
        endOfDay();
    }

    if( (msqid_s=msgget(KEY_USERS_MQ_SECONDI, 0)) == -1){
        if(terminate_p!=1){
            TEST_ERROR;
        }
        endOfDay();
    }

    if( (msqid_d_c=msgget(KEY_USERS_MQ_D_C, 0)) == -1){
        if(terminate_p!=1){
            TEST_ERROR;
        }
        endOfDay();
    }

    if( (msqid_cassa=msgget(KEY_USERS_MQ_CASSA, 0)) == -1){
        if(terminate_p!=1){
            TEST_ERROR;
        }
        endOfDay();
    }

    printf("\t\tUser [pid %d]: is about to read the menu\n", getpid());
    readMenu();

    size_tipo_piatti=getSizeTipo(P);
    primi_finiti=(int *)calloc(size_tipo_piatti,sizeof(int));
    size_tipo_piatti=getSizeTipo(S);
    secondi_finiti=(int *)calloc(size_tipo_piatti,sizeof(int));

    printf("\t\tUser [pid %d]: has read the menu; it's about to pick what to eat\n", getpid());


    entire_order.primo=chooseDishID(P);
    entire_order.secondo=chooseDishID(S);
    if(wantCoffee()){ //rand if it wants coffee
        entire_order.coffee=chooseDishID(D_C); //rand choosing the actual coffee
        printf("\t\tUser [pid %d]: has chosen to drink coffee number %d\n", getpid(),entire_order.coffee);
    }else {
        entire_order.coffee=0;
        printf("\t\tUser [pid %d]: I DON'T want coffee; will be sending 0 to cashier\n", getpid());
    }
    
    printf("\t\tUser [pid %d]: has picked %d as a first e %d as the main course\n", getpid(),entire_order.primo,entire_order.secondo);


    if((availability_mq=getPlate(msqid_p, entire_order.primo, P, getSizeTipo(P))) == -1){
        entire_order.secondo=getPlate(msqid_s, entire_order.secondo, S, getSizeTipo(S));
        entire_order.primo=getPlate(msqid_p, entire_order.primo, P, getSizeTipo(P));
    } else {
        entire_order.primo=availability_mq;
        entire_order.secondo=getPlate(msqid_s, entire_order.secondo, S, getSizeTipo(S));
    }

    free(primi_finiti);
    free(secondi_finiti);

    printf("\t\tUser [pid %d]: has freed memory with ids of finished dishes\n", getpid());

    if( entire_order.primo==0 && entire_order.secondo==0){
        printf("\t\tUser [pid %d]: All dishes are already finished; will be terminating with failure\n", getpid());
        endOfDay();
    }
    

//user goes to the cashier
    printf("\t\tUser [pid %d]: going to the cashier\n", getpid());
    payPlates(msqid_cassa);


//user heads to the tables to eat
    printf("\t\tUser [pid %d]: trying to take a seat and eat\n", getpid());
    
    if(clock_gettime(CLOCK_REALTIME ,&t_start) == -1){ 
        TEST_ERROR;
        endOfDay();
    }
    if(terminate_p==1 || reserveSem(semid_tables,0) == -1){
        if(terminate_p==1){
            not_eaten=1;
            endOfDay();
        }else {
            TEST_ERROR;
            printf("\t\tUser [pid %d]: terminating with failure", getpid());
            endOfDay();
        }
    }
    if(clock_gettime(CLOCK_REALTIME ,&t_end) == -1){ 
        TEST_ERROR;
        endOfDay();
    }
    time_srvc_postazione[T]+=diff_timespec_ns(t_end, t_start);
    eat();
    printf("\t\tUser [pid %d]: finished eating\n", getpid());
    if(releaseSem(semid_tables,0) == -1){
        if(terminate_p==1){
            endOfDay();
        }
        TEST_ERROR;
        endOfDay();
    }

    printf("\t\tUser [pid %d]: ho scelto di prendere il coffee %d (se 0, nessuno)\n", getpid(), entire_order.coffee);

//user goes to get coffee if they chose to buy it
    if(entire_order.coffee>0){
        printf("\t\tUser [pid %d]: going to get my coffee\n", getpid());
        entire_order.coffee=getPlate(msqid_d_c,entire_order.coffee,D_C, getSizeTipo(D_C));
    }
    

    freeMemory();

    printf("\t\tUser [pid %d]: I ate and drank successfully; now going home (terminating with success)\n", getpid());
    endOfMeal();
}

