//responsabile.c
#include "responsabile.h"

int main(int argc,char *argv[]){

    int i, j, ret_val, status;
    int child_pid;
    enum _station op_role, role_max_avg;

    //la parte della simulazione
    struct timespec now;
    clock_gettime(CLOCK_REALTIME ,&now);
    srand(now.tv_nsec);


    changeHandlers();

    readMenu();
    if(stazione[P].size<2 || stazione[S].size<2 || stazione[D_C].size<4){
        printf("Responsabile: Il menu non ha abbastanza alternative; riprovare\nTerminando con errore\n");
        endOfSimulation();
        exit(EXIT_FAILURE);
    }

    read_config();
    if(cnf_values.NOF_WORKERS<NOF_WORKER_ROLES){
        printf("Responsabile: Non ci sono abbastanza operatori per poter iniziare la simulazione; ritentare\nTerminando con errore\n");
        endOfSimulation();
        exit(EXIT_FAILURE);
    }

    for(i=0;i<NOF_WORKER_ROLES+1;i++){
        if(cnf_values.NOF_SEATS[i]==0){
            printf("Errore: Non ci sono posti per sedersi nella stazione %d\n", i);
            endOfSimulation();
            exit(EXIT_FAILURE);
        }
    }

    pid_t kids[cnf_values.NOF_WORKERS+cnf_values.NOF_USERS+1];


    kids_p=kids;


    role_max_avg=biggestValueIndex();
    if(role_max_avg>=NOF_WORKER_ROLES){
        printf("Errore role_max_avg; contiene un ruolo non riconosciuto per gli operatori\n");
        exit(EXIT_FAILURE);
    }

    createIPCs();


    while(NR_DAY<cnf_values.SIM_DURATION){
        unblockSignal(SIGTERM);

        NR_DAY++;

        j=0; //il contatore dell'array di tutti i figli
        
        resetSem(role_max_avg);

        if(terminate_sim==1){
            endOfSimulation();
            exit(EXIT_FAILURE);
        }

        /* Create  NOF_WORKERS processes */
        for (i=0; i<cnf_values.NOF_WORKERS; i++) {
            op_role=i%(NOF_WORKER_ROLES+1);
            switch ((child_pid=fork())) {
                case -1:
                    perror("Errore responsabile switch fork worker\n");
                    exit(EXIT_FAILURE);
                case 0:
                    printf("Responsabile-figlio: il %d figlio ha pid [%d] e ruolo %d\n", j+1, getpid(), op_role);
                    /* La exec (con le environment variables) avverra` dentro la funzione.*/
                    if(op_role>NOF_WORKER_ROLES){
                        printf("Errore creazione figio; ruolo non riconosciuto\n");
                        exit(EXIT_FAILURE);
                    } else if(op_role==C){
                        createCassiere();
                    } else if(op_role==NOF_WORKER_ROLES){
                        switch(role_max_avg){
                            case C:
                                createCassiere();
                            default:
                                createWorkerStazioneCibo(role_max_avg);
                        }
                    } else{
                        createWorkerStazioneCibo(op_role);
                    }
                default:
                    kids_p[j]=child_pid;
                    j++;
                    break;
            } /* switch della fork() */
        } /* end for creazione figli workers*/

        /* Create NOF_USERS processes */
        for (i=0; i<cnf_values.NOF_USERS; i++) {
            switch ((child_pid=fork())) { 
                case -1:
                    perror("Responsabile errore switch fork user\n");
                    exit(EXIT_FAILURE);
                case 0:
                    createUser();
                default: //padre salva pid in array mentre per lo stesso i, il figlio viene creato
                    
                    kids_p[j]=child_pid;
                    j++;
                    break;
            } /* switch della fork() */
        } /* end for creazione figli user */

        // Create feeder
        switch(child_pid=fork()){
            case -1:
                perror("Errore fork feeder\n");
                exit(EXIT_FAILURE);
            case 0:
                if(reserveSem(semid_inizializzazione,ID_READY) == -1){
                    if(terminate_sim!=1)
                        TEST_ERROR;
                    exit(EXIT_FAILURE);
                }

                //aspetto che tutti i proc siano inizializzati
	            
                if( waitSemForZero(semid_inizializzazione, ID_READY) == -1){
                    if(terminate_sim!=1)
                        TEST_ERROR;
                    exit(EXIT_FAILURE);
                }

                feedResources();
                exit(EXIT_SUCCESS);
            default:
                kids_p[j]=child_pid;
                break;
        }

        
        if( reserveSem(semid_inizializzazione, ID_READY) == -1){
            if(terminate_sim!=1){
                TEST_ERROR;
            }
            endOfDay();
            endOfSimulation();
            exit(EXIT_FAILURE);
        }

        //parent waits for all kids to be ready so as to start the simulation

        if( waitSemForZero(semid_inizializzazione, ID_READY) == -1){
            if(terminate_sim!=1){
                TEST_ERROR;
            }
            endOfDay();
            endOfSimulation();
            exit(EXIT_FAILURE);
        }

        alarm(cnf_values.N_NANO_SECS/NANOSECS_IN_SEC*WORKDAY_LENGTH(cnf_values.length_day)); //converting nanosecs in sec (nanosecs = 1 min in sim)
        printf("Responsabile: INIZO GIORNATA\n");

        //LOOP COPIATO DA ESERCIZI SVOLTI DURANTE LE LEZIONI, LEGGERMENTE MODIFICATO PER ADATTARLO AL PROGETTO CORRENTE
        while (1) {
            ret_val = wait(&status);
            if (ret_val == -1) {
                if (errno == ECHILD) {
                    /* Figli finiti: possiamo uscire dal ciclo */
                    break;
                } else if (errno == EINTR) {
                    /* 
                    * Sbloccati da un segnale: dobbiamo
                    * fare di nuovo la wait
                    */
                    if(end_day==1 || terminate_sim==1){
                        endOfDay(); //manda sigterm ai figli
                    }
                    continue;
                } else {
                    TEST_ERROR;
                    endOfDay();
                    endOfSimulation();
                    exit(EXIT_FAILURE);
                }
            }
            /* La wait non ha fallito */
            if (WIFEXITED(status)) {
                switch (WEXITSTATUS(status)) {
                    case EXIT_SUCCESS:
                        break;
                    case EXIT_FAILURE:
                        printf("Responsabile: figlio con failure: %d\n", ret_val);
                        break;
                    default:
                    /* 
                    * Non dovrebbe succedere: i figli non
                    * fanno altri tipi di exit
                    */
                        TEST_ERROR;
                        endOfDay();
                        endOfSimulation();
                        exit(EXIT_FAILURE);
                }
            } else {
                /* 
                * Non dovrebbe succedere:  i figli dovrebbero
                * sempre terminare con una exit(...)
                */
                printf("Responsabile: Nel caso wifexited non sia success/failure; status vale: %d, figlio_pid=%d\n", status, ret_val);
                TEST_ERROR;
                endOfDay();
                endOfSimulation();
                exit(EXIT_FAILURE);
            }
        } /* end ciclo di wait con while(1) */

        if(checkSemForZero(semid_shm, ID_READER) == -1){
            if(errno==EAGAIN){
                printf("Responsabile: All kids have terminated, BUT there has been at least one error: I can't access the shared memory. Terminating with failure\n");
            } else TEST_ERROR;
            endOfDay();
            endOfSimulation();
            exit(EXIT_FAILURE);
        }
        
        printEODData();

        if(cnf_values.OVERLOAD_THRESHOLD<data_simulation->data_today.not_seated){
            printf("THRESHOLD OVERLOAD, chiudendo simulazione con failure nella %d-a giornata\n", NR_DAY);
            endOfSimulation();
            exit(EXIT_FAILURE);
        }

        if(terminate_sim==1){
            printf("Programma interrotto da SIGINT o SIGTERM, completato/i %d giorno/i\n", NR_DAY);
            endOfSimulation();
            exit(EXIT_FAILURE);
        }

    }
    printf("Simulazione finita con successo; giorni di lavoro completati: %d\n",NR_DAY);
    
    endOfSimulation();
    exit(EXIT_SUCCESS);
}

