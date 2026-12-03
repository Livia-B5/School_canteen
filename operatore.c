#include "operatore.h"

int main(int argc, char *argv[]){

    struct sembuf sops[2];
    struct timespec now;
    struct timespec waiting_time;
    void (*work)();
    
    clock_gettime(CLOCK_REALTIME ,&now);
    srand(now.tv_nsec);

    printf("\tWorker [pid %d]: About to block SIGINT\n", getpid());
    blockSignal(SIGINT, NULL);
    changeHandlers();


    printf("\tWorker [pid %d]: pre lettura environment\n", getpid());
    day_sim=readInt(argv[1]);
    readEnvironment();

    calculateTimespecVar(&waiting_time,MAX_TIME_USER*env_var.N_NANO_SECS);


    printf("\tWorker [pid %d]: Dopo environment - il mio ruolo e': %d\n", getpid(), env_var.op_role);
    

    if( (semid_inizializzazione=semget(KEY_SEM_INIZIALIZZAZIONE, 0, 0)) == -1){
        if(terminate_p==1){
            exit(EXIT_SUCCESS);
        }
        TEST_ERROR;
        exit(EXIT_FAILURE);
    }
    if( (semid_shm=semget(KEY_SEM_SHARED_MEMO, 0, 0)) == -1){
        if(terminate_p==1){
            endOfDay(EXIT_SUCCESS);
        }
        TEST_ERROR;
        endOfDay(EXIT_FAILURE);
    }

    resetWorkerData();
    printf("\tWorker [pid %d]: ha resettato le variabili globali per oggi\n", getpid());

    if( (shmid=shmget(KEY_SHARED_DATA,sizeof(struct _data_simulation),0)) == -1){
        if(terminate_p==1){
            endOfDay(EXIT_SUCCESS);
        }
        TEST_ERROR;
        endOfDay(EXIT_FAILURE);
    }
    if( (data_simulation=(struct _data_simulation *)shmat(shmid, NULL, 0)) == (void *) -1){
        if(terminate_p==1){
            endOfDay(EXIT_SUCCESS);
        }
        TEST_ERROR;
        endOfDay(EXIT_FAILURE);
    }
    printf("\tWorker [pid %d]: ha preso l'id della memo condivisa e l'ha attaccata a se stesso\n", getpid());

    //calcolo la message queue id dove i clienti mandano i messaggi, cioe' si mettono in fila
    switch(env_var.op_role){
        case P:
            if( (semid_postazione=semget(KEY_SEM_POSTAZIONE_P, 0, 0)) == -1){
                if(terminate_p==1){
                    endOfDay(EXIT_SUCCESS);
                }
                TEST_ERROR;
                endOfDay(EXIT_FAILURE);
            }

            if( (msq_id_generale= msgget(KEY_USERS_MQ_PRIMI,0)) == -1){
                if(terminate_p==1){
                    endOfDay(EXIT_SUCCESS);
                }
                TEST_ERROR;
                endOfDay(EXIT_FAILURE);
            }
            sizeDishes=getSizeTipo(P);
            work=serveDish;
            break;
        case S:
            if( (semid_postazione=semget(KEY_SEM_POSTAZIONE_S, 0, 0)) == -1){
                if(terminate_p==1){
                    endOfDay(EXIT_SUCCESS);
                }
                TEST_ERROR;
                endOfDay(EXIT_FAILURE);
            }

            if( (msq_id_generale= msgget(KEY_USERS_MQ_SECONDI,0)) == -1){
                if(terminate_p==1){
                    endOfDay(EXIT_SUCCESS);
                }
                TEST_ERROR;
                endOfDay(EXIT_FAILURE);
            }
            sizeDishes=getSizeTipo(S);
            work=serveDish;
            break;
        case C:
            if( (semid_postazione=semget(KEY_SEM_POSTAZIONE_CASSA, 0, 0)) == -1){
                if(terminate_p==1){
                    endOfDay(EXIT_SUCCESS);
                }
                TEST_ERROR;
                endOfDay(EXIT_FAILURE);
            }

            if( (msq_id_generale= msgget(KEY_USERS_MQ_CASSA,0)) == -1){
                if(terminate_p==1){
                    endOfDay(EXIT_SUCCESS);
                }
                TEST_ERROR;
                endOfDay(EXIT_FAILURE);
            }
            work=cassiere;
            break;
        case D_C:
            if( (semid_postazione=semget(KEY_SEM_POSTAZIONE_D_C, 0, 0)) == -1){
                if(terminate_p==1){
                    endOfDay(EXIT_SUCCESS);
                }
                TEST_ERROR;
                endOfDay(EXIT_FAILURE);
            }

            if( (msq_id_generale= msgget(KEY_USERS_MQ_D_C,0)) == -1){
                if(terminate_p==1){
                    endOfDay(EXIT_SUCCESS);
                }
                TEST_ERROR;
                endOfDay(EXIT_FAILURE);
            }
            sizeDishes=getSizeTipo(D_C);
            work=serveDish;
            break;
        default:
            printf("Error, unrecognizable role; worker terminating with FAILURE\n");
            endOfDay(EXIT_FAILURE);
    }
    printf("\tWorker [pid %d]: ha ricavato msq_id degli user per la propria postazione\n",getpid());

    printf("\tWorker [pid %d]: Pre reset shared memory, day: %d\n", getpid(),day_sim);
    if( reserveNoWait(semid_shm,ID_RESET) == -1){
        switch(errno){
            case EAGAIN:
                printf("\tWorker [pid %d]: Non posso risettare la shm; vuol dire che non sono il primo op che raggiunge questo punto\n", getpid());
                break;
            default: 
                if(terminate_p==1){
                    endOfDay(EXIT_SUCCESS);
                }
                TEST_ERROR;
                endOfDay(EXIT_FAILURE);
        }
    } else {
        printf("\tWorker [pid %d]: Sto per mettere a 0 i valori della shared memory\n", getpid());
        resetShMData();
        printf("\tWorker [pid %d]: Ho finito di mettere a 0 i valori della shared memory\n", getpid());

        if(releaseSem(semid_shm,ID_UPDATES_SHM)==-1){
            if(terminate_p==1){
                endOfDay(EXIT_SUCCESS);
            }
            TEST_ERROR;
            endOfDay(EXIT_FAILURE);
        }
    }

    

    //segnalo al padre che sono stato costruito e ho fatto l'inizializzazione
    printf("\tWorker [pid %d]: segnalo al padre che sono stato costruito e ho fatto l'inizializzazione\n", getpid());
    
    while(terminate_p==0 && reserveSemTimed(semid_inizializzazione,ID_READY, &waiting_time) == -1){
        if(terminate_p==1){
            endOfDay(EXIT_SUCCESS);
        }
        if(errno!=EAGAIN){
            TEST_ERROR;
            endOfDay(EXIT_FAILURE);
        }
    }
    //aspetto che tutti i proc siano inizializzati
    printf("\tWorker [pid %d]: aspetto che tutti i proc siano inizializzati\n", getpid());
	
	if(terminate_p==0 && waitSemForZeroTimed(semid_inizializzazione, ID_READY, &waiting_time)==-1){
        if(terminate_p==1){
            endOfDay(EXIT_SUCCESS);
        }
        TEST_ERROR;
        endOfDay(EXIT_FAILURE);
    }

    //comincia il racing per la postazione
    printf("\tWorker [pid %d]: comincia il racing per la postazione\n", getpid());
    errno=0;
    while(terminate_p==0 && reserveSemTimed(semid_postazione,ID_RACING, &waiting_time) == -1){
        if(terminate_p==1){
            endOfDay(EXIT_SUCCESS);
        } else if(errno!=EAGAIN){
            TEST_ERROR;
            printf("\tWorker [pid %d]: %d terminate_p; ma sono stato cmq interrotto\n", getpid(), terminate_p);
            endOfDay(EXIT_FAILURE);
        }
    }

    printf("\tWorker [pid %d]: ho vinto la race\n", getpid());
    if(errno==0 || errno==EAGAIN){
        flg_active_day=1;
    }

    
    while(terminate_p==0){ //continua il ciclo, ma non e' attesa attiva siccome sia reserveSem che msgrcv sono BLOCCANTI
    
        printf("\tWorker [pid %d]: nel main, while, pre flag o altri metodi per svolgere il lavoro\n", getpid());
        if(flg_pausa==ALREADY_ON_BREAK){
    
            sops[0].sem_num = ID_RACING;
            sops[0].sem_op = -1;
            sops[0].sem_flg=0;

            sops[1].sem_num = ID_PAUSE;
            sops[1].sem_op = 1;
            sops[1].sem_flg=0;

            while(terminate_p==0 && semtimedop(semid_postazione, sops, 2, &waiting_time) == -1){
                if(terminate_p==1){
                   endOfDay(EXIT_SUCCESS);
                }
                if(errno!=EAGAIN){
                    TEST_ERROR;
                    endOfDay(EXIT_FAILURE);
                }
            }
            terminate_p==0 ? printf("\tWorker [pid %d]: Ho incrementato sem pause e decrem postazione\n", getpid()) : endOfDay(EXIT_SUCCESS);
            flg_pausa=NO_BREAK;
        }
        
        work();


        if (flg_pausa==GO_ON_BREAK){
            onBreak(); 
        }

    }

    endOfDay(EXIT_SUCCESS);
}
