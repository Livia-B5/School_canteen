//config_files.c
#include "config_files.h"


struct config_values cnf_values;

void read_config(){
    read_config_sim();
	read_config_overload();
	read_config_values();
	printConfigValues();
}

//reads config_values
void read_config_values(){

	char linea[MAX_LINEA]; //riga letta dalla config file

	FILE *fp=fopen("config_values.conf", "r");
	if(fp==NULL){
		perror("fp in config_values da' errore: \n");
		exit(EXIT_FAILURE);
	}
	
	while( fgets(linea, MAX_LINEA,fp) != NULL){

		if(strstr(linea,"NOF_WORKERS=")==linea){
			cnf_values.NOF_WORKERS=readInt(&linea[sizeof("NOF_WORKERS=")-1]);
		} else if(strstr(linea,"NOF_USERS=")==linea){
			cnf_values.NOF_USERS=readInt(&linea[sizeof("NOF_USERS=")-1]);
		} else if(strstr(linea,"AVG_SRVC_PRIMI=")==linea){
			cnf_values.AVG_SRVC[P]=readFloat(&linea[sizeof("AVG_SRVC_PRIMI=")-1]);
		} else if(strstr(linea,"AVG_SRVC_MAIN_COURSE=")==linea){
			cnf_values.AVG_SRVC[S]=readFloat(&linea[sizeof("AVG_SRVC_MAIN_COURSE=")-1]);
		} else if(strstr(linea,"AVG_SRVC_COFFEE=")==linea){
			cnf_values.AVG_SRVC[D_C]=readFloat(&linea[sizeof("AVG_SRVC_COFFEE=")-1]);
		} else if(strstr(linea,"AVG_SRVC_CASSA=")==linea){
			cnf_values.AVG_SRVC[C]=readFloat(&linea[sizeof("AVG_SRVC_CASSA=")-1]);
		} else if(strstr(linea,"NOF_WK_SEATS_PRIMI=")==linea){
			cnf_values.NOF_SEATS[P]=readInt(&linea[sizeof("NOF_WK_SEATS_PRIMI=")-1]);
		} else if(strstr(linea,"NOF_WK_SEATS_SECONDI=")==linea){
			cnf_values.NOF_SEATS[S]=readInt(&linea[sizeof("NOF_WK_SEATS_SECONDI=")-1]);
		} else if(strstr(linea,"NOF_WK_SEATS_COFFEE=")==linea){
			cnf_values.NOF_SEATS[D_C]=readInt(&linea[sizeof("NOF_WK_SEATS_COFFEE=")-1]);
		} else if(strstr(linea,"NOF_WK_SEATS_CASSA=")==linea){
			cnf_values.NOF_SEATS[C]=readInt(&linea[sizeof("NOF_WK_SEATS_CASSA=")-1]);
		} else if(strstr(linea,"NOF_TABLE_SEATS=")==linea){
			cnf_values.NOF_SEATS[T]=readInt(&linea[sizeof("NOF_TABLE_SEATS=")-1]);
		} else if(strstr(linea,"N_NANO_SECS=")==linea){
			cnf_values.N_NANO_SECS=readInt(&linea[sizeof("N_NANO_SECS=")-1]);
		} else if(strstr(linea,"AVG_REFILL_PRIMI=")==linea){
			cnf_values.AVG_REFILL[P]=readInt(&linea[sizeof("AVG_REFILL_PRIMI=")-1]);
		} else if(strstr(linea,"AVG_REFILL_SECONDI=")==linea){
			cnf_values.AVG_REFILL[S]=readInt(&linea[sizeof("AVG_REFILL_SECONDI=")-1]);
		} else if(strstr(linea,"AVG_REFILL_COFFEE=")==linea){
			cnf_values.AVG_REFILL[D_C]=readInt(&linea[sizeof("AVG_REFILL_COFFEE=")-1]);
		} else if(strstr(linea,"MAX_PORZIONI_PRIMI=")==linea){
			cnf_values.MAX_PORZIONI_PRIMI=readInt(&linea[sizeof("MAX_PORZIONI_PRIMI=")-1]);
		} else if(strstr(linea,"MAX_PORZIONI_SECONDI=")==linea){
			cnf_values.MAX_PORZIONI_SECONDI=readInt(&linea[sizeof("MAX_PORZIONI_SECONDI=")-1]);
		} else if(strstr(linea,"NOF_PAUSE=")==linea){
			cnf_values.NOF_PAUSE=readInt(&linea[sizeof("NOF_PAUSE=")-1]);
		} else if(strstr(linea,"PRICE_PRIMI=")==linea){
			cnf_values.PRICE[P]=readFloat(&linea[sizeof("PRICE_PRIMI=")-1]);
		} else if(strstr(linea,"PRICE_SECONDI=")==linea){
			cnf_values.PRICE[S]=readFloat(&linea[sizeof("PRICE_SECONDI=")-1]);
		} else if(strstr(linea,"PRICE_COFFEE=")==linea){
			cnf_values.PRICE[D_C]=readFloat(&linea[sizeof("PRICE_COFFEE=")-1]);
		} else if(strstr(linea,"length_break=")==linea){
			cnf_values.length_break=readInt(&linea[sizeof("length_break=")-1]);
		} else if(strstr(linea,"length_day=")==linea){
			cnf_values.length_day=readInt(&linea[sizeof("length_day=")-1]);
		} else if(strstr(linea,"TIME_EXTREMES_PRIMI=")==linea){
			cnf_values.TIME_EXTREMES[P]=readInt(&linea[sizeof("TIME_EXTREMES_PRIMI=")-1]);
		} else if(strstr(linea,"TIME_EXTREMES_SECONDI=")==linea){
			cnf_values.TIME_EXTREMES[S]=readInt(&linea[sizeof("TIME_EXTREMES_SECONDI=")-1]);
		} else if(strstr(linea,"TIME_EXTREMES_COFFEE=")==linea){
			cnf_values.TIME_EXTREMES[D_C]=readInt(&linea[sizeof("TIME_EXTREMES_COFFEE=")-1]);
		} else if(strstr(linea,"TIME_EXTREMES_CASSA=")==linea){
			cnf_values.TIME_EXTREMES[C]=readInt(&linea[sizeof("TIME_EXTREMES_CASSA=")-1]);
		} 
	}
	fclose(fp);
	fflush(NULL);
}


//reads threshold overload --> if reached, simulation must terminate
void read_config_overload(){

	char linea[MAX_LINEA]; //riga letta dalla config file

	FILE *fp=fopen("config_overload.conf", "r");
	if(fp==NULL){
		perror("fp in config_threshold da' errore, %s\n");
		exit(EXIT_FAILURE);
	}
	
	while( fgets(linea, MAX_LINEA,fp) != NULL){
		if(strstr(linea,"OVERLOAD_THRESHOLD=")==linea)
			cnf_values.OVERLOAD_THRESHOLD=readInt(&linea[sizeof("OVERLOAD_THRESHOLD=")-1]);
	}
	fclose(fp);
	fflush(NULL);
}

//reads duration of simulation in days
void read_config_sim(){

	char linea[MAX_LINEA]; //riga letta dalla config file

	FILE *fp=fopen("config_timeout.conf", "r");
	if(fp==NULL){
		perror("fp in config_sim da' errore, %s\n");
		exit(EXIT_FAILURE);
	}
	
	while( fgets(linea, MAX_LINEA,fp) != NULL){
		if(strstr(linea,"SIM_DURATION=")==linea)
			cnf_values.SIM_DURATION=readInt(&linea[sizeof("SIM_DURATION=")-1]);
	}
	fclose(fp);
	fflush(NULL);
}



//prints all configuration values
void printConfigValues(){

	printf("AVG_SRVC_PRIMI=%d\n", cnf_values.AVG_SRVC[P]);
	printf("AVG_SRVC_MAIN_COURSE=%d\n",cnf_values.AVG_SRVC[S]);
	printf("AVG_SRVC_COFFEE=%d\n",cnf_values.AVG_SRVC[D_C]);
	printf("AVG_SRVC_CASSA=%d\n\n", cnf_values.AVG_SRVC[C]);

	printf("NOF_WORKERS=%d\n",cnf_values.NOF_WORKERS);
	printf("NOF_USERS=%d\n\n",cnf_values.NOF_USERS);

	printf("NOF_WK_SEATS_PRIMI=%d\n",cnf_values.NOF_SEATS[P]);
	printf("NOF_WK_SEATS_SECONDI=%d\n",cnf_values.NOF_SEATS[S]);
	printf("NOF_WK_SEATS_COFFEE=%d\n",cnf_values.NOF_SEATS[D_C]);
	printf("NOF_WK_SEATS_CASSA=%d\n",cnf_values.NOF_SEATS[C]);
	printf("NOF_TABLE_SEATS=%d\n\n",cnf_values.NOF_SEATS[T]);
	
	printf("SIM_DURATION=%d\n",cnf_values.SIM_DURATION);
	printf("N_NANO_SECS=%d\n\n",cnf_values.N_NANO_SECS);
	printf("OVERLOAD_THRESHOLD=%d\n\n",cnf_values.OVERLOAD_THRESHOLD);
	
	printf("AVG_REFILL_PRIMI=%d\n",cnf_values.AVG_REFILL[P]);
	printf("AVG_REFILL_SECONDI=%d\n",cnf_values.AVG_REFILL[S]);
	printf("AVG_REFILL_COFFEE=%d\n\n",cnf_values.AVG_REFILL[D_C]);

	printf("MAX_PORZIONI_PRIMI=%d\n",cnf_values.MAX_PORZIONI_PRIMI);
	printf("MAX_PORZIONI_SECONDI=%d\n\n",cnf_values.MAX_PORZIONI_SECONDI);

	printf("NOF_PAUSE=%d\n",cnf_values.NOF_PAUSE);
	printf("PRICE_PRIMI=%.2f\n",cnf_values.PRICE[P]);
	printf("PRICE_SECONDI=%.2f\n",cnf_values.PRICE[S]);
	printf("PRICE_COFFEE=%.2f\n\n",cnf_values.PRICE[D_C]);

	printf("TIME_EXTREMES_PRIMI=%d\n",cnf_values.TIME_EXTREMES[P]);
	printf("TIME_EXTREMES_SECONDI=%d\n",cnf_values.TIME_EXTREMES[S]);
	printf("TIME_EXTREMES_COFFEE=%d\n",cnf_values.TIME_EXTREMES[D_C]);
	printf("TIME_EXTREMES_CASSA=%d\n",cnf_values.TIME_EXTREMES[C]);
	
	printf("length_break=%d\n",cnf_values.length_break);
	printf("length_day=%d\n",cnf_values.length_day);
	printf("-------------------------------------------------------------------------------------------\n\n\n");
}


