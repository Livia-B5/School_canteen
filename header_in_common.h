//librerie_comuni.h

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#ifndef LIB_COMUNI

#define LIB_COMUNI

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <errno.h>
#include <string.h>

#include <limits.h>

#ifndef _NO_IPC_
#include <sys/wait.h>

#include <time.h>

#include <sys/signal.h>


#include "semafori.h"

#include <sys/shm.h>
#include <sys/msg.h>
#include <sys/types.h> //per portabilita'
#endif


#define NOF_WORKER_ROLES 4
#define MAX_LINEA 256

#define RANDOM(x) (rand()%(x)) //SOLO fa vedere un nr da 0 a x random, magari per le pause casuali, le probabilita'

//stampa pid, riga codice, errore, e stringa errore
//FUNZIONE INLINE COPIATA DA ESERCIZI SVOLTI DURANTE LE LEZIONI
#define TEST_ERROR    if (errno) {fprintf(stderr, \
					   "%s:%d: PID=%5d: Error %d (%s)\n",\
					   __FILE__,\
					   __LINE__,\
					   getpid(),\
					   errno,\
					   strerror(errno));}



enum _station{P, S, D_C, C, T}; //primi, secondi, dolce/coffee, cassa, table -------- da controllare che non ci sia un else o default per i role



struct _data_today{
	int nr_day_simulation;

	int served_users_today;
    int not_served_users_today;
    int served_users_tipo[NOF_WORKER_ROLES];
	int not_seated;

	int distributed_plates_today;
    int distributed_tipo_today[NOF_WORKER_ROLES-1];

	int leftover_plates_today;
    int leftover_tipo_today[NOF_WORKER_ROLES-1];

    double waiting_time_today;
    double waiting_time_tipo[NOF_WORKER_ROLES+1];

	double avg_user_waiting_time_today;
    double avg_tipo_user_waiting_time_today[NOF_WORKER_ROLES+1];

    
	int breaks;
};

struct _data_simulation{

    int tot_served_users;
    int tot_not_served_user;
    int served_users_tipo[NOF_WORKER_ROLES-1];
    float avg_served_users_per_day;
    float avg_not_served_users_per_day;

    int tot_distributed_plates;
    int tot_distributed_tipo[NOF_WORKER_ROLES-1];

    int tot_leftovers;
    int tot_leftovers_tipo[NOF_WORKER_ROLES-1];

    float avg_distributed_plates_per_day;
    float avg_distributed_tipo_per_day[NOF_WORKER_ROLES-1];

    float avg_leftovers_per_day;
    float avg_leftovers_tipo_per_day[NOF_WORKER_ROLES-1];


    double avg_user_waiting_time_in_sim;
    double avg_tipo_user_waiting_time_in_sim[NOF_WORKER_ROLES+1];
    
    double tot_waiting_time_sim;
    double tot_waiting_time_sim_tipo[NOF_WORKER_ROLES+1];


    int nof_active_workers_today;
    int tot_active_workers_sim;

    float avg_breaks_today;
    float tot_breaks_sim;

    float money_today;
    float tot_money_sim;
    float avg_money_per_day;

	struct _data_today data_today;
};




#define NANOSECS_IN_SEC 1000000000


//MQ keys
#define KEY_USERS_MQ_PRIMI 0x1234//KEY_USERS_MQ_* --> key da usare dai user per mettersi in fila nelle staz di distribuz o per serdersi
#define KEY_USERS_MQ_SECONDI 0x1235
#define KEY_USERS_MQ_D_C 0x1236
#define KEY_USERS_MQ_CASSA 0x1237


//SEM keys
#ifndef _USER_
//SEM keys
#define KEY_SEM_POSTAZIONE_P 0x1235
#define KEY_SEM_POSTAZIONE_S 0x1236
#define KEY_SEM_POSTAZIONE_D_C 0x1237
#define KEY_SEM_POSTAZIONE_CASSA 0x1238
#endif
#define KEY_SEM_TABLE_SEATS 0x1243 //sedersi e mangiare
#define KEY_SEM_INIZIALIZZAZIONE 0x1244 //segnalare al responsabile che sono pronti per la giornata

#define KEY_SEM_SHARED_MEMO 0x1250

//SHM keys
#define KEY_SHARED_DATA 0x1235



//id per semid_inizializzazione
#define ID_READY 0

//id per semid_postazione
#define ID_RACING 0
#define ID_PAUSE 1
//per stazioni di erogaz cibo (ancora semid_postazione)
#define ID_LEFTOVERS 2
#define NOF_SEM_PRE_PIATTI 3

//id per il sem table
#define ID_EATING 0

//id per semid_shm
#define ID_UPDATES_SHM 0
#define ID_CALCULATING 1
#define ID_RESET 2
#define ID_READER 3
#define ID_W_T_USERS 4


#ifdef _KIDS_
enum ansr {MISSING, PRESENT, COFFEE, PAID, INTERRUPTED};

struct choice_menu{
    int primo;
    int secondo;
    int coffee;
};

struct _choice{
    long mtype;
    pid_t pid;
    int order;
};

struct message_checkout{
    long mtype;
    pid_t pid;
    struct choice_menu order;
};

struct answer{
    long mtype; //dove metto il pid dell'utente
    pid_t pid;
    enum ansr op_answer;
};

#endif

int readInt(char *linea);
float readFloat(char *linea);


#endif


