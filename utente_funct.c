#include "utente.h"

//globali
struct choice_menu entire_order;
int semid_queue_stazione, semid_shm, shmid, not_eaten, msqid_shm, semid_inizializzazione;
long long N_NANO_SECS;
int *primi_finiti;
int *secondi_finiti;

struct _data_simulation *data_simulation;

double time_srvc_postazione[NOF_WORKER_ROLES+1];

volatile sig_atomic_t terminate_p=0;

//per prendere il piatto, riceve l'id dell coda generale della stazione, il piatto e il ruolo di stazione/operatore
int getPlate(int msqid_gen, int plate, enum _station station, int piatti_rimasti){

    struct _choice choice;
    struct answer msg_answer;
    struct timespec t_start, t_end;
    int flg_pausa=0;
    static int try_in_queue=0;


    choice.mtype=1;
    choice.pid=getpid();
    choice.order=plate;

    if(station==P){
        if(try_in_queue==0){
            flg_pausa==IPC_NOWAIT;
        }
        try_in_queue++;
    }

    if(clock_gettime(CLOCK_REALTIME,&t_start) == -1){
        TEST_ERROR;
        endOfDay();
    }

    if(msgsnd(msqid_gen, &choice, sizeof(struct _choice)-sizeof(long), flg_pausa) == -1){
        if(terminate_p==1){
            endOfDay();
        } else if(errno==EAGAIN){ //se mq e' piena, ritorna -1 cosi' va nell'altra fila e ci riprova dopo
            return -1;
        }
        TEST_ERROR;
        endOfDay();
    }

   

    printf("\t\tUser [pid %d]: I sent my choice to station - %d\n", getpid(), station);
    
    if(terminate_p==1 || msgrcv(msqid_gen, &msg_answer, sizeof(struct answer)-sizeof(long), getpid(), 0) == -1){
        if(terminate_p!=1){
            TEST_ERROR;
        } else{
            printf("\t\tUser [pid %d]: first msgrcv in station %d has been interrupted; will send --int-- to worker; errno settato a %d\n", getpid(), station, errno);
            blockSignal(SIGTERM, NULL);
            choice.pid=1;
            if(msgsnd(msqid_gen, &choice, sizeof(struct _choice)-sizeof(long), 0) == -1){
                TEST_ERROR;
            }
        }
        endOfDay();
    }

    if(msg_answer.op_answer==INTERRUPTED){
        endOfDay();
    }

    if(msg_answer.op_answer==MISSING){
        choice.mtype=msg_answer.pid;
    }
    while (msg_answer.op_answer==MISSING && piatti_rimasti>0){
        
        piatti_rimasti--;
        printf("\t\tUser [pid %d]: my choice %d in station %d is already finished\n", getpid(), plate, station);
        plate=chooseDishID(station);

        choice.order=plate;

        if(terminate_p==1 || msgsnd(msqid_gen, &choice, sizeof(struct _choice)-sizeof(long), 0) == -1){
            if(terminate_p!=1){
                TEST_ERROR;
            } else{
                printf("\t\tUser [pid %d]: has received SIGTERM/interrupted send; now sending --int-- message to worker\n", getpid());
                blockSignal(SIGTERM, NULL);
                choice.pid=1;
                if(msgsnd(msqid_gen, &choice, sizeof(struct _choice)-sizeof(long), 0) == -1){
                    TEST_ERROR;
                }
            }
            endOfDay();
        }

        if(terminate_p==1 || msgrcv(msqid_gen, &msg_answer, sizeof(struct answer)-sizeof(long), getpid(), 0) == -1){
            if(terminate_p!=1){
                TEST_ERROR;
            } else {
                printf("\t\tUser [pid %d]: has received SIGTERM/interrupted rcv; now sending --int-- message to worker\n", getpid());
                blockSignal(SIGTERM, NULL);
                choice.pid=1;
                if(msgsnd(msqid_gen, &choice, sizeof(struct _choice)-sizeof(long), 0) == -1){
                    TEST_ERROR;
                }
            }
            endOfDay();
        }
    }
    
    if(clock_gettime(CLOCK_REALTIME,&t_end) == -1){
        TEST_ERROR;
        endOfDay();
    }

    if(msg_answer.op_answer==INTERRUPTED || terminate_p==1){
        endOfDay();
    }
    
    //se non ci sono piu' primi/secondi
    if(msg_answer.op_answer==MISSING)
        plate=0;
    printf("\t\tUser [pid %d]: final plate taken is %d - station %d\n", getpid(), plate, station);
    time_srvc_postazione[station]+=diff_timespec_ns(t_end, t_start);
    printf("\t\tUser [pid %d]: Leaving station %d; I waited %f min\n", getpid(), station, time_srvc_postazione[station]);
    return plate;
}

int eat_or_leave(){
    return RANDOM(101)>49 ? 1 : 0;
}




int chooseDishID(enum _station station){

    int id=0,i=0, piatto=0, size_dishes=0;
    int *piatti_finiti;

    switch(station){
        case P:
            piatti_finiti=primi_finiti;
            piatto=entire_order.primo;
            break;
        case S:
            piatti_finiti=secondi_finiti;
            piatto=entire_order.secondo;
            break;
        default:
            break;
    }

    //se l'ordine primo NON e' 0, quindi ha gia' scelto un primo - in tal caso, questa funz viene chiamata
    //solo se quel piatto e' finito - quindi aggiungo questo numero id all'array di piatti che non sono finiti
    if(piatto!=0){ //scrolla l'array finche' trova un el "vuoto", ovvero 0 (calloc lo riempie automaticamente)
        while(piatti_finiti[i]!=0){
            i++;
        }
        printf("\t\tUser [pid %d]: Staz %d: il primo el vuoto ha i %d\n", getpid(), station, i);
        piatti_finiti[i]=piatto;
    }
    
    size_dishes=getSizeTipo(station);

    //inizio a scrollare nell'array di primi finiti; se un el in esso e' uguale ad id o id vale 0
    //allora calcolo un valore randomico da dare all'id, poi ricontrollo l'array mettendo i a 0
    for(i=0;i<size_dishes;i++){
        if(id == piatto || id==0){
            id=stazione[station].ids[RANDOM(size_dishes)];
            printf("\t\tUser [pid %d]: Staz %d: piatto scelto randomicamente e'- %d\n", getpid(), station,id);
            i=0;
        }
    }

    printf("\t\tUser [pid %d]: Staz %d: Piatto definitivo e' %d\n", getpid(), station, id);
    return id;
}

int wantCoffee(){
    return RANDOM(101)>49 ? 1 : 0;
}

void payPlates(int msqid_gen){

    struct answer msg_answer;
    //o globale, o solo con if op=cassiere:::
    struct message_checkout msg_checkout;
    struct _choice choice;
    struct timespec t_start, t_end;

    msg_checkout.mtype=1;
    msg_checkout.pid=getpid();
    msg_checkout.order=entire_order;

    printf("\t\tUser [pid %d]: in msg_checkout, il primo ordine vale %d\n", getpid(), msg_checkout.order.primo);
    printf("\t\tUser [pid %d]: in msg_checkout, il secondo ordine vale %d\n", getpid(), msg_checkout.order.secondo);

    if(terminate_p==1){
        endOfDay();
    }
    
    if(clock_gettime(CLOCK_REALTIME,&t_start) == -1){ 
        TEST_ERROR;
        printf("\t\tUser [pid %d]: Errore getting start time - payPlates\n", getpid());
        endOfDay();
    }

 
    
    if((msgsnd(msqid_gen, &msg_checkout, sizeof(struct message_checkout)-sizeof(long), 0)) == -1){
        if(terminate_p!=1){
            TEST_ERROR;
        } else {
            blockSignal(SIGTERM, NULL);
            msg_checkout.pid=1;
            if((msgsnd(msqid_gen, &msg_checkout, sizeof(struct message_checkout)-sizeof(long), 0)) == -1){
                TEST_ERROR;
            }
        }
        endOfDay();
    }
    
    
    if(msgrcv(msqid_gen, &msg_answer, sizeof(struct answer)-sizeof(long), getpid(), 0) == -1){ //il primo nella fila, deve controllare che sia caffe'
        if(terminate_p!=1){
            TEST_ERROR;
        } else{
            printf("\t\tUser [pid %d]: first msgrcv in station %d has been interrupted; will send --int-- to worker\n", getpid(), C);
            blockSignal(SIGTERM, NULL);
            choice.pid=1;
            if(msgsnd(msqid_gen, &choice, sizeof(struct _choice)-sizeof(long), 0) == -1){
                TEST_ERROR;
            }
        }
        endOfDay();
    }

    if(msg_answer.op_answer==COFFEE){
        printf("\t\tUser [pid %d]: ho ricevuto la domanda se voglio coffee - CASSA\n", getpid());
    }else {
        printf("\t\tUtente [pid %d]: operatore ha risposto con %d, non con caffe' %d; esco con failure\n", getpid(), msg_answer.op_answer, COFFEE);
        exit(EXIT_FAILURE);
    }
    choice.order=entire_order.coffee;
    choice.mtype=msg_answer.pid;
    choice.pid=getpid();
    if(terminate_p==1){
        choice.pid=1;
    }
    if(msgsnd(msqid_gen, &choice, sizeof(struct _choice)-sizeof(long), 0) == -1){
        if(terminate_p!=1){
            TEST_ERROR;
        } else {
            choice.pid=1;
            blockSignal(SIGTERM, NULL);
            if(msgsnd(msqid_gen, &choice, sizeof(struct _choice)-sizeof(long), 0) == -1){
                TEST_ERROR;
            }
        }
        endOfDay();
    }

    

    printf("\t\tUser [pid %d]: ho mandato la mia risposta alla CASSA\n", getpid());
    
    //se sono qua, ho gia' mandato il send sopra ==> op ha gia' un msg da leggere e io non devo mandargli un altro
    if(terminate_p==1 || msgrcv(msqid_gen, &msg_answer, sizeof(struct answer)-sizeof(long), getpid(),0) == -1){
        if(terminate_p!=1){
            TEST_ERROR;
        } else{
            printf("\t\tUser [pid %d]: first msgrcv in station %d has been interrupted; will send --int-- to worker\n", getpid(), C);
            blockSignal(SIGTERM, NULL);
            choice.pid=1;
            if(msgsnd(msqid_gen, &choice, sizeof(struct _choice)-sizeof(long), 0) == -1){
                TEST_ERROR;
            }
        }
        endOfDay();
    }

    if(clock_gettime(CLOCK_REALTIME,&t_end) == -1){
        TEST_ERROR;
        endOfDay();
    }
    if(msg_answer.op_answer==INTERRUPTED){
        endOfDay();
    } else if(msg_answer.op_answer!=PAID){
        printf("\t\tUser [pid %d]: final response from cashier isn't PAID or INTERRUPTED; terminating with failure\n", getpid());
        endOfDay();
    }

    time_srvc_postazione[C]+=diff_timespec_ns(t_end, t_start);

    printf("\t\tUser [pid %d]: Ho finito dal cassiere; ho aspettato %f nanosec\n", getpid(), time_srvc_postazione[C]);
}

void eat(){
    int flg_sleep1,flg_sleep2;
    struct timespec eating_time;
    long long eating_time_n;
    sigset_t mask;


    flg_sleep1= (entire_order.primo)>0 ? 1 : 0;
    flg_sleep2= (entire_order.secondo)>0 ? 1 : 0;
    printf("\t\tUser [pid %d]: mangio per %d min, perche' flg1=%d di %d min e flg2=%d di %d min\n", getpid(),flg_sleep1*eating_time_primi+flg_sleep2*eating_time_secondi,flg_sleep1,eating_time_primi,flg_sleep2,eating_time_secondi);
    
    eating_time_n=((long long)(flg_sleep1*eating_time_primi+flg_sleep2*eating_time_secondi))*N_NANO_SECS;
    printf("\t\tUser [pid %d]: EATING_TIME_N %lld, nanosec %lld\n", getpid(),eating_time_n, N_NANO_SECS);
    calculateTimespecVar(&eating_time, eating_time_n);
    
    blockSignal(SIGTERM, NULL);
    sigemptyset (&mask); // inizializzo maschera vuota
    sigaddset (&mask, SIGTERM); // aggiungo SIGTERM
    if(terminate_p==1 || sigtimedwait(&mask, NULL, &eating_time) > 0){ //la funzione restituisce il segnale che ha trovato prima dello scadere del tempo
        printf("\t\tUser [pid %d]: eating interrupted, terminating with failure\n", getpid());
        endOfDay();
    } else {
        if(errno!=EAGAIN){ //EAGAIN - la syscall ha restituito -1 solo perche' e' scaduto il tempo specificato
            TEST_ERROR;
            endOfDay();
        }
    }
    
    unblockSignal(SIGTERM);
}

void calculateTimespecVar(struct timespec *tempo, long long nsecs){
    printf("\t\tUser [pid %d]: calcolo time coversion per il sonno di %lld nsecs\n", getpid(), nsecs);
    tempo->tv_sec=nsecs / NANOSECS_IN_SEC;
    tempo->tv_nsec=nsecs % NANOSECS_IN_SEC;
    printf("\t\tUser [pid %d]: il sonno dovrebbe durare %ld sec, %ld nsec\n", getpid(), tempo->tv_sec, tempo->tv_nsec);
}


//fine giornata
void sigTermHandler(int signal){
    terminate_p=1;
}

void endOfDay(){
    blockSignal(SIGTERM, NULL);
    printf("\t\tUser [pid %d]: User nell'endOfDay()\n", getpid());

    if(checkSemForZero(semid_inizializzazione, 0) == -1 && (errno==EAGAIN || errno==EINVAL)){
        exit(EXIT_FAILURE);
    }
    
    if(reserveSem(semid_shm, ID_UPDATES_SHM) != -1){
        declareUnservedUser();
        printf("\t\tUser [pid %d]: Sono stato interrotto => endOfDay(); dopo dichiarazione unserved\n", getpid());
    } else{
        printf("\t\tUser [pid %d]: errore reserve sem semid_shm id_udpates_shm\n", getpid());
        TEST_ERROR;
        exit(EXIT_FAILURE);
    }
    printf("\t\tUser [pid %d]: dopo reserve sem semid_shm id_udpates_shm\n", getpid());
    if(not_eaten==1){
        data_simulation->data_today.not_seated++;
    }
    if(reserveSem(semid_shm, ID_W_T_USERS) == -1){
        TEST_ERROR;
        exit(EXIT_FAILURE);
    }
    printf("\t\tUser [pid %d]: PRE RELEASE reserve sem semid_shm id_udpates_shm\n", getpid());
    if(releaseSem(semid_shm, ID_UPDATES_SHM) == -1){
        TEST_ERROR;
        exit(EXIT_FAILURE);
    }
    printf("\t\tUser [pid %d]: DOPO RELEASE sem semid_shm id_udpates_shm\n", getpid());
    if(reserveSem(semid_shm, ID_READER) == -1){
        TEST_ERROR;
        exit(EXIT_FAILURE);
    }

    if(data_simulation!=NULL) {
        if(shmdt(data_simulation)!=0){
            printf("\t\tUser [pid %d]: non sono potuto sganciare la memoria\n", getpid());
            TEST_ERROR;
            exit(EXIT_FAILURE);
        } else {
            printf("\t\tUser [pid %d]: ho sganciato la memoria\n", getpid());
        }
    }
    freeMemory();
    printf("\t\tUser [pid %d]: end of endOfDay; terminating with failure\n", getpid());
    exit(EXIT_FAILURE);
}

//ha mangiato con successo
void endOfMeal(){
    blockSignal(SIGTERM, NULL);
    printf("\t\tUser [pid %d]: User nell'endOfMeal()\n", getpid());
    
    if(reserveSem(semid_shm, ID_UPDATES_SHM) != -1){
        declareServedUser();
        printf("\t\tUser [pid %d]: Sono nell'inizio di endOfMEAL\n", getpid());
        updateWaitingTime();
        printf("\t\tUser [pid %d]: endOfMeal(); dopo waiting time updated\n", getpid());
    } else{
        TEST_ERROR;
        exit(EXIT_FAILURE);
    }
    if(reserveSem(semid_shm, ID_W_T_USERS) == -1){
        TEST_ERROR;
        exit(EXIT_FAILURE);
    }
    if(releaseSem(semid_shm, ID_UPDATES_SHM) == -1){
        TEST_ERROR;
        exit(EXIT_FAILURE);
    }
    if(reserveSem(semid_shm, ID_READER) == -1){
        TEST_ERROR;
        exit(EXIT_FAILURE);
    }

    if(data_simulation!=NULL) {
        if(shmdt(data_simulation)!=0){
            printf("\t\tUser [pid %d]: non sono potuto sganciare la memoria\n", getpid());
            TEST_ERROR;
            exit(EXIT_FAILURE);
        } else {
            printf("\t\tUser [pid %d]: ho sganciato la memoria\n", getpid());
        }
    }

    printf("\t\tUtente [pid %d]: fine endOfMeal; esco con success\n", getpid());
    exit(EXIT_SUCCESS);
}

void readEnvironment(){
    N_NANO_SECS=atol(getenv("N_NANO_SECS"));
}

void declareUnservedUser(){
    data_simulation->tot_not_served_user++;
    data_simulation->data_today.not_served_users_today++;
}

void declareServedUser(){
    data_simulation->tot_served_users++;
    data_simulation->data_today.served_users_today++;
    
    if(entire_order.primo>0){
        data_simulation->data_today.served_users_tipo[P]++;
        data_simulation->served_users_tipo[P]++;
    }
    if(entire_order.secondo>0){
        data_simulation->data_today.served_users_tipo[S]++;
        data_simulation->served_users_tipo[S]++;
    }
    if(entire_order.coffee>0){
        data_simulation->data_today.served_users_tipo[D_C]++;
        data_simulation->served_users_tipo[D_C]++;
    }
}

void updateWaitingTime(){
    int i=0;
    printf("\t\tUser [pid %d]: dentro update waiting time\n", getpid());
    for(i=0;i<NOF_WORKER_ROLES+1;i++){
        data_simulation->tot_waiting_time_sim_tipo[i]+=time_srvc_postazione[i];

        data_simulation->data_today.waiting_time_tipo[i]+=time_srvc_postazione[i];
        data_simulation->tot_waiting_time_sim+=time_srvc_postazione[i];
        
        data_simulation->data_today.waiting_time_today+=time_srvc_postazione[i];
    }
    printf("\t\tUser [pid %d]: alla fine di update waiting time\n", getpid());
}


double diff_timespec_ns(struct timespec time2, struct timespec time1) {
    long long sec_diff = (long long)time2.tv_sec - (long long)time1.tv_sec;
    long long nsec_diff = (long long)time2.tv_nsec - (long long)time1.tv_nsec;
    double tempo=0;
    // se la differenza degli nsec e' neg, allora "estraggo" un sec e lo converto in nsec
    if (nsec_diff < 0) {
        sec_diff--;
        nsec_diff += NANOSECS_IN_SEC;
    }

    tempo=(double)((sec_diff * NANOSECS_IN_SEC) + nsec_diff)/N_NANO_SECS; //nel caso volessimo cambiare il valore di N_NANO_SECS
    printf("\t\tUser [pid %d]: ho aspettato in %f min\n", getpid(), tempo);
    return tempo;
}



void blockSignal(int signal, sigset_t *orig_mask){
    sigset_t mask;
    
    sigemptyset (&mask);
    sigaddset (&mask, signal);

    if (sigprocmask(SIG_BLOCK, &mask, orig_mask) == -1){
        printf("\t\tUser [pid %d]: Errore Sigprocmask sigblock\n", getpid());
        TEST_ERROR;
        exit(EXIT_FAILURE);
    } else {
        printf("\t\tUser [pid %d]: I blocked signal %d\n", getpid(), signal);
    }
}

void unblockSignal(int signal){
    sigset_t mask;
    
    sigemptyset (&mask);
    sigaddset (&mask, signal);

    if (sigprocmask(SIG_UNBLOCK, &mask, NULL) == -1){
        printf("\t\tUser [pid %d]: Errore Sigprocmask sigunblock\n", getpid());
        TEST_ERROR;
        exit(EXIT_FAILURE);
    } else {
        printf("\tWorker [pid %d]: I unblocked signal %d\n", getpid(), signal);
    }
}
