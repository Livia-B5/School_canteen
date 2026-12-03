//operatore_funct.c
#include "operatore.h"


//var globali
int flg_pausa=NO_BREAK, flg_active_day=0, sizeDishes=0;//goes on break if flg_pausa is 1; active only if worker has started a shift; types of dishes in thet station
int msq_id_generale;
int semid_msg, semid_inizializzazione, semid_postazione,semid_shm; //per recuperare un msg(choice-ordine); per segnalare la fine dell'inizializzazione; delle risorse e racing postazione,della shmid; 
int shmid;
int day_sim;

struct _worker_today worker_today;


struct _data_simulation *data_simulation;

struct _env env_var;

volatile sig_atomic_t terminate_p=0, go_to_next_client=0; //sigatom_atomicity, it will do change the value even if it receives a signal mid instruction; volatile-reads the value each time instead of relying on cache

//se la risposta iniziale e' missing, chiede al cliente un piatto, tante volte quante ci sono tipi di piatti
void serveDish(){

    struct _choice choice;
    struct answer msg_answer;

    long long t_erogazione=0;
    int plate, i=0;
    struct timespec request;
    int piatti_rimasti=sizeDishes;
    sigset_t mask;

    while(terminate_p==0){
        alarm((env_var.N_NANO_SECS/NANOSECS_IN_SEC)*MAX_TIME_USER);
        if(msgrcv(msq_id_generale,&choice,sizeof(struct _choice)-sizeof(long),1,0) == -1){
            if(terminate_p==1){
                endOfDay(EXIT_SUCCESS);
            }else {
                if(errno!=EINTR&&go_to_next_client==1){
                    TEST_ERROR;
                    endOfDay(EXIT_FAILURE);
                }
            }
        } else {
            go_to_next_client=0;
            break;
        }
        alarm(0);
    }
    if(terminate_p==1){
        endOfDay(EXIT_SUCCESS);
    }

    if(choice.pid==1){
        choice.pid=1;
        choice.mtype=1;
        blockSignal(SIGTERM, NULL);
        printf("\tWorker [pid %d]: Received msg that we're being interrupted; I'm going to send one back for another op to read it\n", getpid());
        if(msgsnd(msq_id_generale, &choice, sizeof(struct _choice)-sizeof(long),0)==-1){
            TEST_ERROR;                
        }
        endOfDay(EXIT_SUCCESS);
    }

    msg_answer.op_answer=gestisciRisorse(choice.order); 
    msg_answer.mtype=choice.pid;
    msg_answer.pid=getpid();

    if(flg_pausa==0){
        decideBreak();
    }
        
    while(piatti_rimasti>0 && msg_answer.op_answer==MISSING && go_to_next_client==0){
            
        if(terminate_p==1 || msgsnd(msq_id_generale, &msg_answer, sizeof(struct answer)-sizeof(long),0) == -1){
            if(terminate_p==1){
                msg_answer.op_answer=INTERRUPTED;
                blockSignal(SIGTERM, NULL);
                printf("\tWorker [pid %d]: One of my msgsnd with user %d has been interrupted, I have to send INTERRUPTED as an answer\n", getpid(), msg_answer.op_answer);
                if(msgsnd(msq_id_generale, &msg_answer, sizeof(struct answer)-sizeof(long),0)==-1){
                    TEST_ERROR;
                }
                endOfDay(EXIT_SUCCESS);
            }
            TEST_ERROR;
            endOfDay(EXIT_FAILURE);
        }
 
        alarm((env_var.N_NANO_SECS/NANOSECS_IN_SEC)*MAX_TIME_USER);//worker waits MAX_TIME_USER min for user to respond; otherwise it switches users
        if(msgrcv(msq_id_generale, &choice, sizeof(struct _choice)-sizeof(long), msg_answer.pid,0) == -1){
            if(terminate_p==1){
                msg_answer.op_answer=INTERRUPTED;
            } else if(errno==EINTR  && go_to_next_client==1){
                printf("\tWorker [pid %d]: User %ld hasn't answered in %d min; switching to another user\n", getpid(), msg_answer.mtype, MAX_TIME_USER);
            } else{
                TEST_ERROR;
                endOfDay(EXIT_FAILURE);
            }
        } else{
            
            if(choice.pid==1){
                endOfDay(EXIT_SUCCESS);
            } else {
                msg_answer.op_answer=gestisciRisorse(choice.order);
            }
            piatti_rimasti--;
        }
    }

    alarm(0);

    if(go_to_next_client==0){

        if(flg_pausa==0){
            decideBreak();
        }
        printf("\tWorker [pid %d]: time extr-%d, svg_srvc-%d\n",getpid(), env_var.EROGAZIONE_TIME_EXTREMES, env_var.AVG_SRVC);
        if(msg_answer.op_answer==PRESENT){
            t_erogazione = (long long)((double)(DISTRIB_TIME(env_var.EROGAZIONE_TIME_EXTREMES,(env_var.AVG_SRVC * 100)))    /100*env_var.N_NANO_SECS);
        } else t_erogazione=0;
        printf("\tWorker [pid %d]: t_erogazione %lld\n",getpid(),t_erogazione);

        calculateTimespecVar(&request, t_erogazione);
            
        blockSignal(SIGTERM, NULL);
        sigemptyset(&mask);
        sigaddset(&mask, SIGTERM);
        errno==0;
        if(msg_answer.op_answer!=INTERRUPTED){
            if(terminate_p==1 || sigtimedwait(&mask, NULL, &request) > 0){ //la funzione restituisce il segnale che ha trovato pending prima dello scadere del tempo
                printf("\tWorker cassiere [pid %d]: il segnale per la fine giornata e' stato ricevuto pre sonno oppure mentre \"dorme\"\n", getpid());
                endOfDay(EXIT_SUCCESS);
            } else {
                unblockSignal(SIGTERM);
                if(errno!=EAGAIN ){ //EAGAIN - la syscall ha restituito -1 solo perche' e' sacduto il tempo specificato
                    TEST_ERROR;
                    endOfDay(EXIT_FAILURE);
                }
            }
        }

        if(terminate_p==1 || msgsnd(msq_id_generale, &msg_answer, sizeof(struct answer)-sizeof(long),0) == -1){
            if(terminate_p==1){
                msg_answer.op_answer=INTERRUPTED;
                blockSignal(SIGTERM, NULL);
                printf("\tWorker [pid %d]: My final msgsnd with user %d has been interrupted, I have to send INTERRUPTED as an answer\n", getpid(), msg_answer.op_answer);
                if(msgsnd(msq_id_generale, &msg_answer, sizeof(struct answer)-sizeof(long),0)==-1){
                    TEST_ERROR;
                }
                endOfDay(EXIT_SUCCESS);
            }
            TEST_ERROR;
            endOfDay(EXIT_FAILURE);
        }

        printf("\tWorker [pid %d]: ha mandato la risposta %d per il piatto %d dell'user di pid [%ld]\n",getpid(),msg_answer.op_answer,choice.order,msg_answer.mtype);
    }
}


enum ansr gestisciRisorse(int id_plate){

    if( reserveNoWait(semid_postazione, NOF_SEM_PRE_PIATTI+getPosizioneSem(env_var.op_role,id_plate)) == -1){
        if(errno==EAGAIN){
            return MISSING;
        } else if(errno==EINTR && terminate_p==1){
            return INTERRUPTED;
        }else {
            printf("\tWorker [pid %d]: errore gestisci Risorse()", getpid());
            TEST_ERROR;
            endOfDay(EXIT_FAILURE);
        }
    } else {
        worker_today.distributed.distributed_plates++;
    }
    return PRESENT;
}



void decideBreak(){
    flg_pausa= (RANDOM(101)>49 && worker_today.nr_breaks<=env_var.NOF_PAUSE) ? GO_ON_BREAK : NO_BREAK;
    if(flg_pausa==GO_ON_BREAK){
        if(reserveNoWait(semid_postazione, ID_PAUSE) == -1){
            if(errno==EAGAIN){
                printf("\tWorker [pid %d]: Sono l'unico lavoratore nella mia postazione\n", getpid());
                flg_pausa=NO_BREAK;
            } else {
                TEST_ERROR;
                endOfDay(EXIT_FAILURE);
            }
        }
    }
    if (flg_pausa==GO_ON_BREAK) printf("\tWorker [pid %d]: faro' la pausa dopo aver finito con l'utente\n",getpid());
    else printf("\tWorker [pid %d]: non faro' la pausa\n",getpid());
}


//updates shared memory, sets to 0 its "daily" variables so they won't have dirty values once the break is over, then it sleeps
void onBreak(){

    struct timespec request;
    sigset_t mask;
    blockSignal(SIGTERM, NULL);
    flg_pausa=ALREADY_ON_BREAK;
    
    //if worker can't release its position, it terminates in failure; otherwise it continues with its updates
    //ID_PAUSA HAS ALREADY BEEN RESERVED WHEN WORKER DECIDED TO GO ON BREAK
    if( releaseSem(semid_postazione, ID_RACING) != 0){
        TEST_ERROR;
        exit(EXIT_FAILURE);
    }

    //it can proceed with the update now
    if(reserveSem(semid_shm, ID_UPDATES_SHM) == -1){
        TEST_ERROR;
        exit(EXIT_FAILURE);
    }

    updateShMData();
        
    if(releaseSem(semid_shm, ID_UPDATES_SHM) == -1){
        TEST_ERROR;
        exit(EXIT_FAILURE);
    }

    resetWorkerData();
    worker_today.nr_breaks++;
    
    printf("\tWorker [pid %d]: vado in pausa per %d sec\n",getpid(), env_var.length_break);
    calculateTimespecVar(&request, env_var.N_NANO_SECS*env_var.length_break);

    sigemptyset(&mask);
    sigaddset(&mask, SIGTERM);
    if(terminate_p==1 || sigtimedwait(&mask,NULL,&request) > 0){
        endOfDay(EXIT_SUCCESS);
    } else {
        if(errno!=EAGAIN){
            TEST_ERROR;
            endOfDay(EXIT_FAILURE);
        }
    }
    unblockSignal(SIGTERM);
}


void cassiere(){

    struct _choice choice;
    struct answer msg_answer;
    struct message_checkout msg_checkout;

    long long t_erogazione;
    float val_tot=0;
    struct timespec request;
    sigset_t mask;

    while(terminate_p==0){
        alarm((env_var.N_NANO_SECS/NANOSECS_IN_SEC)*MAX_TIME_USER);
        if((msgrcv(msq_id_generale,&msg_checkout,(sizeof(struct message_checkout)-sizeof(long)),1,0)) == -1){
            if(terminate_p==1){
                endOfDay(EXIT_SUCCESS);
            }else {
                if(errno!=EINTR&&go_to_next_client==1){
                    TEST_ERROR;
                    endOfDay(EXIT_FAILURE);
                }
            }
        } else {
            go_to_next_client=0;
            break;
        }
        alarm(0);
    }
    if(terminate_p==1){
        endOfDay(EXIT_SUCCESS);
    }

    if(msg_checkout.pid==1){
        msg_checkout.pid=1;
        msg_checkout.mtype=1;
        blockSignal(SIGTERM, NULL);
        printf("\tWorker cassiere [pid %d]: Received msg that we're being interrupted; I'm going to send one back for another op to read it\n", getpid());
        if(msgsnd(msq_id_generale, &msg_checkout, sizeof(struct message_checkout)-sizeof(long),0)==-1){
            TEST_ERROR;                
        } 
        endOfDay(EXIT_SUCCESS);
    }

    if(msg_checkout.order.primo>0){
        val_tot+=env_var.PRICE_PRIMI;
        printf("\tWorker cassiere [pid %d]: Val_tot dopo order primo: %f\n", getpid(), val_tot);
    } else{
        printf("\tWorker [pid %d]: Utente [pid %d] non ha ordinato nessun primo: %d\n", getpid(), msg_checkout.pid, msg_checkout.order.primo);
    }

    if(msg_checkout.order.secondo>0){
        val_tot+=env_var.PRICE_SECONDI;
        printf("\tWorker cassiere [pid %d]: Val_tot dopo order secondo: %f\n", getpid(), val_tot);
    }else{
        printf("\tWorker [pid %d]: Utente [pid %d] non ha ordinato nessun secondo: %d\n", getpid(), msg_checkout.pid, msg_checkout.order.secondo);
    }

    printf("\tWorker cassiere [pid %d]: calcola la somma dei primi ordini: vale %f\n",getpid(), val_tot);

    if(flg_pausa==0){
        decideBreak();
    }

    msg_answer.mtype=msg_checkout.pid;
    msg_answer.op_answer=COFFEE;
    msg_answer.pid=getpid();
    //chiediamo se vuole caffe'
    if(terminate_p==1 || msgsnd(msq_id_generale, &msg_answer, sizeof(struct answer)-sizeof(long),0) == -1){
        if(terminate_p==1){
            msg_answer.op_answer=INTERRUPTED;
            blockSignal(SIGTERM, NULL);
            printf("\tWorker cassiere [pid %d]: My final msgsnd with user %d has been interrupted, I have to send INTERRUPTED as an answer\n", getpid(), msg_answer.op_answer);
            if(msgsnd(msq_id_generale, &msg_answer, sizeof(struct answer)-sizeof(long),0)==-1){
                TEST_ERROR;                
            }
            endOfDay(EXIT_SUCCESS);
        }
        TEST_ERROR;
        endOfDay(EXIT_FAILURE);
    }else printf("\tWorker [pid %d]: Ho appena chiesto l'utente se vuole il caffe'\n", getpid());

    alarm(MAX_TIME_USER*(env_var.N_NANO_SECS/NANOSECS_IN_SEC));
    if(msgrcv(msq_id_generale, &choice, sizeof(struct _choice)-sizeof(long), msg_answer.pid,0) == -1){
        if((terminate_p==1)){
            msg_answer.op_answer=INTERRUPTED;
        } else if(errno==EINTR  && go_to_next_client==1){
            printf("\tWorker [pid %d]: User %ld hasn't answered in %d min; switching to another user\n", getpid(), msg_answer.mtype, MAX_TIME_USER);
        } else{
            TEST_ERROR;
        }
    }else {
        
        printf("\tWorker [pid %d]: User has responded with %d to the question of whether it wants coffee\n", getpid(), choice.order);
        if(choice.pid==1){
            endOfDay(EXIT_SUCCESS);
        } else msg_answer.op_answer=PAID;
    }
    
    alarm(0);


    if(go_to_next_client==0){
        if(flg_pausa==0){
            decideBreak();
        }
        if(choice.order>0){
            val_tot+=env_var.PRICE_COFFEE;
            printf("\tWorker cassiere [pid %d]: l'utente pid [%d], %d caffe'\n",getpid(), msg_checkout.pid, choice.order);
        } else printf("\tWorker [pid %d]: user ha scelto di non bere il caffe'\n", getpid());
        
        printf("\tWorker [pid %d]: cassiere pre calcolo random tempo erogazione\n", getpid());
        t_erogazione = (long long)((double)(DISTRIB_TIME(env_var.EROGAZIONE_TIME_EXTREMES,(env_var.AVG_SRVC * 100)))    /100*env_var.N_NANO_SECS);
        printf("\tWorker [pid %d]: cassiere dopo calcolo erogaz (%lld) e pre time conversion\n", getpid(), t_erogazione);
        calculateTimespecVar(&request, t_erogazione);
        printf("\tWorker cassiere [pid %d]: pre sonno\n",getpid());

        blockSignal(SIGTERM, NULL);
        if(msg_answer.op_answer!=INTERRUPTED){
            sigemptyset (&mask); // inizializzo maschera vuota
            sigaddset (&mask, SIGTERM); // aggiungo SIGTERM
            errno=0;
            if(terminate_p==1 || sigtimedwait(&mask, NULL, &request) > 0){ //la funzione restituisce il segnale che ha trovato prima dello scadere del tempo
                printf("\tWorker cassiere [pid %d]: il segnale per la fine giornata e' stato ricevuto pre sonno oppure mentre \"dorme\"\n", getpid());
                endOfDay(EXIT_SUCCESS);
            } else {
                unblockSignal(SIGTERM);
                if(errno!=EAGAIN){ //EAGAIN - la syscall ha restituito -1 solo perche' e' scaduto il tempo specificato
                    TEST_ERROR;
                } else unblockSignal(SIGTERM);
            }
            printf("\tWorker cassiere [pid %d]: dopo sonno e pre risposta\n",getpid());
        } 

        
        if(msgsnd(msq_id_generale, &msg_answer, sizeof(struct answer)-sizeof(long),0) == -1){
            if(terminate_p==1){
                msg_answer.op_answer=INTERRUPTED;
                blockSignal(SIGTERM, NULL);
                printf("\tWorker cassiere [pid %d]: My final msgsnd with user %d has been interrupted, I have to send INTERRUPTED as an answer\n", getpid(), msg_answer.op_answer);
                if(msgsnd(msq_id_generale, &msg_answer, sizeof(struct answer)-sizeof(long),0)==-1){
                    TEST_ERROR;
                }
                endOfDay(EXIT_SUCCESS);
            }
            TEST_ERROR;
            endOfDay(EXIT_FAILURE);
        }
        worker_today.distributed.money_today+=val_tot;
        printf("\tWorker cassiere [pid %d]: cassiere ha detto all'user di pid [%d] che paghera' %.2f euro\n",getpid(),choice.pid,val_tot);
    }
}



void updateShMData(){

    //solo se sta andando in pausa per la prima volta oppure viene terminato e non ha ancora fatto una pausa, puo' dire che e'
    //un nuovo operatore per la giornata e incrementa il nr di op attivi
    if(worker_today.nr_breaks==0 && flg_active_day==1){
        data_simulation->nof_active_workers_today++;
        data_simulation->tot_active_workers_sim++;
    }

    if(flg_pausa==ALREADY_ON_BREAK){
        data_simulation->tot_breaks_sim++;
        data_simulation->data_today.breaks++;
    }
    
    switch(env_var.op_role){
        case C:
            data_simulation->money_today += worker_today.distributed.money_today;
            data_simulation->tot_money_sim += worker_today.distributed.money_today;
            break;
        default:
            data_simulation->tot_distributed_plates += worker_today.distributed.distributed_plates;
            data_simulation->data_today.distributed_plates_today += worker_today.distributed.distributed_plates;

            data_simulation->tot_distributed_tipo[env_var.op_role] += worker_today.distributed.distributed_plates;
            data_simulation->data_today.distributed_tipo_today[env_var.op_role] += worker_today.distributed.distributed_plates;

            break;
    }

}



//setting variables to 0 because worker just started their shift or because they're getting back from their break
void resetWorkerData(){
    switch(env_var.op_role){
        case C:
            worker_today.distributed.money_today=0;
            break;
        default:
            worker_today.distributed.distributed_plates=0;
            break;
    }
}

//setting to 0 SHM values because they're dirty
void resetShMData(){
    int i=0;

    if(day_sim==1){
        data_simulation->tot_served_users=0;
        data_simulation->tot_not_served_user=0;
        data_simulation->avg_served_users_per_day=0;
        data_simulation->avg_not_served_users_per_day=0;

        data_simulation->tot_distributed_plates=0;
        
        data_simulation->tot_leftovers=0;
        
        data_simulation->avg_distributed_plates_per_day=0;
        
        data_simulation->avg_leftovers_per_day=0;
        
        data_simulation->avg_user_waiting_time_in_sim=0;
        data_simulation->tot_waiting_time_sim=0;
        
        data_simulation->data_today.avg_user_waiting_time_today=0;
        
        data_simulation->tot_active_workers_sim=0;

        data_simulation->avg_breaks_today=0;
        data_simulation->tot_breaks_sim=0;

        data_simulation->tot_money_sim=0;
        data_simulation->avg_money_per_day=0;

        for(i=0;i<NOF_WORKER_ROLES-1;i++){
            data_simulation->tot_distributed_tipo[i]=0;
            data_simulation->tot_leftovers_tipo[i]=0;
            data_simulation->avg_distributed_tipo_per_day[i]=0;
            data_simulation->avg_leftovers_tipo_per_day[i]=0;
            data_simulation->served_users_tipo[i]=0;
        }

        for(i=0;i<NOF_WORKER_ROLES+1;i++){
            data_simulation->avg_tipo_user_waiting_time_in_sim[i]=0;
            data_simulation->tot_waiting_time_sim_tipo[i]=0;
            data_simulation->data_today.avg_tipo_user_waiting_time_today[i]=0; //puo' stare qua; il valore sara' sovrascritto quando si fa la divisione
        }
    }

    data_simulation->data_today.nr_day_simulation=day_sim;

    data_simulation->money_today=0;
	data_simulation->data_today.served_users_today=0;
    data_simulation->data_today.not_served_users_today=0;

    data_simulation->nof_active_workers_today=0;
    
	data_simulation->data_today.distributed_plates_today=0;
	data_simulation->data_today.leftover_plates_today=0;
    data_simulation->data_today.waiting_time_today=0;
    
	data_simulation->data_today.breaks=0;

    for(i=0;i<NOF_WORKER_ROLES-1;i++){
        data_simulation->data_today.distributed_tipo_today[i]=0;
        data_simulation->data_today.leftover_tipo_today[i]=0;
        data_simulation->data_today.served_users_tipo[i]=0;
    }

    for(i=0;i<NOF_WORKER_ROLES+1;i++){
        data_simulation->data_today.waiting_time_tipo[i]=0;
    }

    data_simulation->data_today.not_seated=0;
}

//Signal handler for SIGTERM --> when day ends because of alarm or forced interruption
void sigTermHandler(int signal){ 
    terminate_p=1;
}

//Signal handler for SIGALRM --> user hasn't responded in a long time, worker has to go to another client
void sigAlarmHandler(int signal){ 
    go_to_next_client=1;
}

//devono aspettare che tutti gli user finiscano prima di leggere tutti i msg nella queue
void endOfDay(const int type_exit){
    struct sembuf sops;
    struct message_checkout msg_checkout;
    struct answer msg_answer;
    struct _choice choice;

    blockSignal(SIGTERM, NULL);
    blockSignal(SIGALRM, NULL);

    printf("\tWorker [pid %d]: Triggerato sigTermHandler\n", getpid());

    if(checkSemForZero(semid_inizializzazione, 0) == -1 && (errno==EAGAIN || errno==EINVAL)){
        exit(EXIT_FAILURE);
    }
    

    msg_answer.op_answer=INTERRUPTED;
    if(env_var.op_role==C){
        while(msgrcv(msq_id_generale,&msg_checkout,(sizeof(struct message_checkout)-sizeof(long)),0,IPC_NOWAIT|MSG_NOERROR) != -1){
            if(msg_checkout.pid!=1){
                msg_answer.mtype=msg_checkout.pid;
                msgsnd(msq_id_generale,&msg_answer,(sizeof(struct answer)-sizeof(long)),0);
            }
        }
        printf("\tWorker Cashier [pid %d]: Tutti gli utenti nella mia fila %d sono finiti\n", getpid(), env_var.op_role);
    } else {
        while( msgrcv(msq_id_generale,&choice,sizeof(struct _choice)-sizeof(long),0,IPC_NOWAIT|MSG_NOERROR) != -1){
            if(choice.pid!=1){
                msg_answer.mtype=choice.pid;
                msgsnd(msq_id_generale,&msg_answer,(sizeof(struct answer)-sizeof(long)),0);
            }
        }
        printf("\tWorker [pid %d]: Tutti gli utenti nella mia fila %d sono finiti\n", getpid(), env_var.op_role);
    }




    if(reserveSem(semid_shm, ID_UPDATES_SHM) == -1){
        printf("\tWorker [pid %d]: errore reserve sem degli updates sulla shm\n", getpid());
        TEST_ERROR;
        exit(EXIT_FAILURE);
    }
    if(flg_pausa!=ALREADY_ON_BREAK){
        updateShMData(); //aggiorno le statistiche solo se non sta tornando da una pausa
    }
    printf("\tWorker [pid %d]: post updateShMData() and pre leftovers\n", getpid());
    calculateLeftovers();
    
    //se sono l'ultimo op, faccio i calcoli sulle statistiche; se no, avviso che non lo sono
    
    if(reserveSem(semid_shm,ID_CALCULATING)==-1){
        TEST_ERROR;
        exit(EXIT_FAILURE);
    }

    if( checkSemForZero(semid_shm, ID_CALCULATING) == 0) {
        if( releaseSem(semid_shm,ID_UPDATES_SHM) == -1){
            TEST_ERROR;
            exit(EXIT_FAILURE);
        } else printf("\tWorker [pid %d]: Sono l'ultimo op, permetto agli user di finire\n", getpid());

        if( waitSemForZero(semid_shm,ID_W_T_USERS) == -1){
            TEST_ERROR;
            exit(EXIT_FAILURE);
        } else printf("\tWorker [pid %d]: Gli utenti sono a 0\n", getpid());
        
        if( reserveSem(semid_shm,ID_UPDATES_SHM) == -1){
            TEST_ERROR;
            exit(EXIT_FAILURE);
        } else printf("\tWorker [pid %d]: Ho ripreso l'accesso alla memo\n", getpid());
        
        calculateAvgStatistics();
    } else {
        if(errno==EAGAIN){
            printf("\tWorker [pid %d]: NON e' l'ultimo op, non puo' fare i calcoli per aggiornare le statistiche\n", getpid());
        }
        else {
            TEST_ERROR;
            exit(EXIT_FAILURE);
        }
    }

    if(releaseSem(semid_shm, ID_UPDATES_SHM) == -1){
        TEST_ERROR;
        exit(EXIT_FAILURE);
    }

    if(waitSemForZero(semid_shm, ID_W_T_USERS)==-1){
        TEST_ERROR;
        exit(EXIT_FAILURE);
    }
    
    if(env_var.op_role==C){
        while(msgrcv(msq_id_generale,&msg_checkout,(sizeof(struct message_checkout)-sizeof(long)),0,IPC_NOWAIT|MSG_NOERROR) != -1);
        printf("\tWorker cashier [pid %d]: Tutti i msg mia fila %d con qualsiasi tipo sono finiti\n", getpid(), env_var.op_role);
    } else {
        while( msgrcv(msq_id_generale,&choice,sizeof(struct _choice)-sizeof(long),0,IPC_NOWAIT|MSG_NOERROR) != -1);
        printf("\tWorker [pid %d]: Tutti i msg mia fila %d con qualsiasi tipo sono finiti\n", getpid(), env_var.op_role);
    }
    

    //detaching la shared memory
    if(data_simulation!=NULL) {
        if(shmdt(data_simulation)!=0){
            printf("\tWorker [pid %d]: non sono potuto sganciare la memoria\n", getpid());
            TEST_ERROR;
        } else {
            printf("\tWorker [pid %d]: ho sganciato la memoria\n", getpid());
        }
    }
    freeMemory();

    if( reserveSem(semid_shm,ID_READER) == -1){
        TEST_ERROR;
        exit(EXIT_FAILURE);
    }

    exit(type_exit); //termina alla fine della giornata
}


void calculateAvgStatistics(){
    int i;
    data_simulation->data_today.nr_day_simulation=day_sim;
    data_simulation->avg_served_users_per_day = (float)data_simulation->tot_served_users / day_sim;
    data_simulation->avg_not_served_users_per_day = (float)data_simulation->tot_not_served_user / day_sim;

    data_simulation->avg_distributed_plates_per_day = (float)data_simulation->tot_distributed_plates / day_sim;
    printf("data_simulation->avg_distributed_plates_per_day %f= data_simulation->tot_distributed_plates %d / day_sim %d\n",  data_simulation->avg_distributed_plates_per_day, data_simulation->tot_distributed_plates, day_sim);

    data_simulation->avg_leftovers_per_day = (float)data_simulation->tot_leftovers / day_sim;
    printf("data_simulation->avg_leftovers_per_day %f= data_simulation->tot_leftovers %d / day_sim %d\n",  data_simulation->avg_leftovers_per_day, data_simulation->tot_leftovers, day_sim);

    if(data_simulation->tot_served_users != 0){
        data_simulation->avg_user_waiting_time_in_sim = (double)data_simulation->tot_waiting_time_sim / data_simulation->tot_served_users;
        printf("data_simulation->avg_user_waiting_time_in_sim %f= data_simulation->tot_waiting_time_sim %f / data_simulation->tot_served_users %d\n",  data_simulation->avg_user_waiting_time_in_sim, data_simulation->tot_waiting_time_sim, data_simulation->tot_served_users);
    } else {
        printf("\tWorker [pid %d]: metto avg waiting time per user in sim a 0 perche' data_simulation->tot_served_users=0\n", getpid());
        data_simulation->avg_user_waiting_time_in_sim=0;
    }

    if( data_simulation->data_today.served_users_today != 0){
        data_simulation->data_today.avg_user_waiting_time_today = (double)data_simulation->data_today.waiting_time_today / data_simulation->data_today.served_users_today;
        printf("data_simulation->data_today.avg_user_waiting_time_today %f = data_simulation->data_today.waiting_time_today %f / data_simulation->data_today.served_users_today %d",data_simulation->data_today.avg_user_waiting_time_today,data_simulation->data_today.waiting_time_today,data_simulation->data_today.served_users_today);
    } else{
        printf("\tWorker [pid %d]: metto avg waiting time per user today a 0 perche' data_simulation->data_today.served_users_today=0\n", getpid());
        data_simulation->data_today.avg_user_waiting_time_today=0;
    }

    data_simulation->avg_breaks_today = (float)data_simulation->data_today.breaks / data_simulation->nof_active_workers_today;
    printf("data_simulation->avg_breaks_today %f= data_simulation->data_today.breaks %d / data_simulation->nof_active_workers_today %d\n", data_simulation->avg_breaks_today, data_simulation->data_today.breaks, data_simulation->nof_active_workers_today);

    data_simulation->avg_money_per_day = data_simulation->tot_money_sim / day_sim;
    printf("data_simulation->avg_money_per_day %f= data_simulation->tot_money_sim %f / day_sim %d\n", data_simulation->avg_money_per_day, data_simulation->tot_money_sim, day_sim);
    
    printf("\tWorker [pid %d]: avg calculation - pre for nof_worker_roles-1\n", getpid());

    for(i=0;i<NOF_WORKER_ROLES-1;i++){
        data_simulation->avg_distributed_tipo_per_day[i] = (float)data_simulation->tot_distributed_tipo[i] / day_sim;
        printf("data_simulation->avg_distributed_tipo_per_day[%d] %f= data_simulation->tot_distributed_tipo[%d] %d / day_sim %d\n", i, data_simulation->avg_distributed_tipo_per_day[i], i, data_simulation->tot_distributed_tipo[i], day_sim);

        data_simulation->avg_leftovers_tipo_per_day[i] = (float)data_simulation->tot_leftovers_tipo[i] / day_sim;
        printf("data_simulation->avg_leftovers_tipo_per_day[%d] %f= data_simulation->tot_leftover_tipo[%d] %d / day_sim %d\n", i, data_simulation->avg_leftovers_tipo_per_day[i], i, data_simulation->tot_leftovers_tipo[i], day_sim);
    }

    for(i=0;i<NOF_WORKER_ROLES+1;i++){
        if(i!=C && i!=T){
            if(data_simulation->data_today.served_users_tipo[i] != 0){
                data_simulation->data_today.avg_tipo_user_waiting_time_today[i] = (float)data_simulation->data_today.waiting_time_tipo[i] / data_simulation->data_today.served_users_tipo[i];
                printf("data_simulation->data_today.avg_tipo_user_waiting_time_today[%d] %f= data_simulation->data_today.waiting_time_tipo[%d] %f / data_simulation->data_today.served_users_tipo[%d] %d\n", i, data_simulation->avg_tipo_user_waiting_time_in_sim[i], i, data_simulation->tot_waiting_time_sim_tipo[i], i, data_simulation->data_today.served_users_tipo[i]);
            } else{
                printf("\tWorker [pid %d]: metto avg waiting time per user today nella staz %d a 0 perche' data_simulation->data_today.served_users_tipo[%d]=0\n", getpid(), i, i);
                data_simulation->data_today.avg_tipo_user_waiting_time_today[i] = 0;
            }


            if(data_simulation->served_users_tipo[i] != 0){
                data_simulation->avg_tipo_user_waiting_time_in_sim[i] = (double)data_simulation->tot_waiting_time_sim_tipo[i] / data_simulation->served_users_tipo[i];
                printf("data_simulation->avg_tipo_user_waiting_time_in_sim[%d] %f= data_simulation->tot_waiting_time_sim_tipo[%d] %f / data_simulation->served_users_tipo[%d] %d\n", i, data_simulation->avg_tipo_user_waiting_time_in_sim[i], i, data_simulation->tot_waiting_time_sim_tipo[i], i, data_simulation->served_users_tipo[i]);
            } else {
                printf("\tWorker [pid %d]: metto avg waiting time per user in sim nella staz %d a 0 perche' data_simulation->served_users_tipo[%d]=0\n", getpid(), i, i);
                data_simulation->avg_tipo_user_waiting_time_in_sim[i]=0;
            }
        } else {
            if(data_simulation->data_today.served_users_today != 0){
                data_simulation->data_today.avg_tipo_user_waiting_time_today[i] = (double)data_simulation->data_today.waiting_time_tipo[i] / data_simulation->data_today.served_users_today;
                printf("data_simulation->data_today.avg_tipo_user_waiting_time_today[%d] %f= data_simulation->data_today.waiting_time_tipo[%d] %f / data_simulation->data_today.served_users_tipo[%d] %d\n", i, data_simulation->avg_tipo_user_waiting_time_in_sim[i], i, data_simulation->tot_waiting_time_sim_tipo[i], i, data_simulation->data_today.served_users_tipo[i]);
            } else{
                printf("\tWorker [pid %d]: metto avg waiting time per user today nella staz %d a 0 perche' data_simulation->data_today.served_users_tipo[%d]=0\n", getpid(), i, i);
                data_simulation->data_today.avg_tipo_user_waiting_time_today[i] = 0;
            }

            if(data_simulation->tot_served_users != 0){
                data_simulation->avg_tipo_user_waiting_time_in_sim[i] = (double)data_simulation->tot_waiting_time_sim_tipo[i] / data_simulation->tot_served_users;
                printf("data_simulation->avg_tipo_user_waiting_time_in_sim[%d] %f= data_simulation->tot_waiting_time_sim_tipo[%d] %f / data_simulation->served_users_tipo[%d] %d\n", i, data_simulation->avg_tipo_user_waiting_time_in_sim[i], i, data_simulation->tot_waiting_time_sim_tipo[i], i, data_simulation->served_users_tipo[i]);
            } else {
                printf("\tWorker [pid %d]: metto avg waiting time per user in sim nella staz %d a 0 perche' data_simulation->tot_served_users=0\n", getpid(), i);
                data_simulation->avg_tipo_user_waiting_time_in_sim[i]=0;
            }
        }
    }

    printf("\tWorker [pid %d]: Ho calcolato le averages\n", getpid());
}


void calculateLeftovers(){
    if( reserveNoWait(semid_postazione, ID_LEFTOVERS) == -1){
        switch(errno){
            case EAGAIN:
                printf("\tWorker [pid %d]: leftovers gia' updated\n", getpid());
                break;
            case EFBIG:
                printf("\tWorker [pid %d]: sono un cassiere, non ho leftovers\n", getpid());
                break;
            default: 
                TEST_ERROR;
                exit(EXIT_FAILURE);
        }
    } else {
        union semun arg;
        unsigned short leftovers[getSizeTipo(env_var.op_role)+NOF_SEM_PRE_PIATTI];
        int i=0;
        struct msqid_ds buf;

        arg.array=leftovers;

        if(semctl(semid_postazione,0,GETALL,arg) == -1){
            printf("\tWorker [pid %d]: non sono riuscito a prendere i valori dei leftovers\n", getpid());
            TEST_ERROR;
            exit(EXIT_FAILURE);
        } else {
            //fare delle funzioni per togliere il size siccome non controlla che non sia 0
            for(i=NOF_SEM_PRE_PIATTI;i<getSizeTipo(env_var.op_role)+NOF_SEM_PRE_PIATTI;i++){
                data_simulation->tot_leftovers += arg.array[i];
                data_simulation->tot_leftovers_tipo[env_var.op_role] += arg.array[i];

                data_simulation->data_today.leftover_plates_today += arg.array[i];
                data_simulation->data_today.leftover_tipo_today[env_var.op_role] += arg.array[i];
                printf("\tWorker [pid %d]: Leftovers piatto id %d [pos%d]: %d\n", getpid(),stazione[env_var.op_role].ids[i-NOF_SEM_PRE_PIATTI], i, arg.array[i]);
            }
        }

    }
    

}

void readEnvironment(){
    env_var.op_role=readInt(getenv("op_role"));
    env_var.AVG_SRVC=readInt(getenv("AVG_SRVC"));
    env_var.NOF_PAUSE=readInt(getenv("NOF_PAUSE"));
    env_var.length_break=readInt(getenv("length_break"));

    if(env_var.op_role==C){
        env_var.PRICE_PRIMI=readFloat(getenv("PRICE_PRIMI"));
        env_var.PRICE_SECONDI=readFloat(getenv("PRICE_SECONDI"));
        env_var.PRICE_COFFEE=readFloat(getenv("PRICE_COFFEE"));
    }

    env_var.EROGAZIONE_TIME_EXTREMES=readInt(getenv("EROGAZIONE_TIME_EXTREMES"));
    env_var.N_NANO_SECS=readInt(getenv("N_NANO_SECS"));
}

void calculateTimespecVar(struct timespec *tempo, long long nsecs){
    printf("\tWorker [pid %d]: calcolo time coversion per il sonno di %lld nsecs\n", getpid(), nsecs);
    tempo->tv_sec=nsecs / NANOSECS_IN_SEC;
    tempo->tv_nsec=nsecs % NANOSECS_IN_SEC;
    printf("\tWorker [pid %d]: il sonno dovrebbe durare %ld sec, %ld nsec\n", getpid(), tempo->tv_sec, tempo->tv_nsec);
}



void blockSignal(int signal, sigset_t *orig_mask){
    sigset_t mask;
    
    sigemptyset (&mask);
    sigaddset (&mask, signal);

    if (sigprocmask(SIG_BLOCK, &mask, orig_mask) == -1){
        printf("\tWorker [pid %d]: Errore Sigprocmask sigblock\n", getpid());
        TEST_ERROR;
        endOfDay(EXIT_FAILURE);
    } else {
        printf("\tWorker [pid %d]: I blocked signal %d\n", getpid(), signal);
    }
}

void unblockSignal(int signal){
    sigset_t mask;
    
    sigemptyset (&mask);
    sigaddset (&mask, signal);

    if (sigprocmask(SIG_UNBLOCK, &mask, NULL) == -1){
        printf("\tWorker [pid %d]: Errore Sigprocmask sigunblock\n", getpid());
        TEST_ERROR;
        endOfDay(EXIT_FAILURE);
    } else {
        printf("\tWorker [pid %d]: I unblocked signal %d\n", getpid(), signal);
    }
}


void changeHandlers(){
    sigset_t  my_mask, my_mask1;
	struct sigaction sa, sa1;

    sa.sa_handler = sigTermHandler;
	sa.sa_flags = 0;
	sigemptyset(&my_mask);
    sigaddset(&my_mask, SIGALRM);
	sa.sa_mask = my_mask;
	if(sigaction(SIGTERM, &sa, NULL) == -1) {
        printf("\tWorker [pid %d]: Cannot set a user-defined handler for SIGTERM\n", getpid());
        TEST_ERROR;
        exit(EXIT_FAILURE);
    } else printf("\tWorker [pid %d]: SIGTERM handler succesfully changed\n", getpid());

    sa1.sa_flags = 0;
	sigemptyset(&my_mask1);
	sa1.sa_mask = my_mask1;
    sa1.sa_handler = sigAlarmHandler;
    if(sigaction(SIGALRM, &sa1, NULL) == -1) {
        printf("\tWorker [pid %d]: Cannot set a user-defined handler for signal SIGALRM\n", getpid());
        TEST_ERROR;
        exit(EXIT_FAILURE);
    } else printf("\tWorker [pid %d]: SIGALRM handler succesfully changed\n", getpid());
}

