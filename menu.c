//menu.c
#include "menu.h"

//globali
struct categorie_cibo stazione[NOF_WORKER_ROLES-1];
struct linea_menu** menu=NULL;
int nr_linee=0;

struct linea_menu** readMenu(){
	int i;
	char linea[MAX_LINEA]; //riga letta dal menu'
	char *tok=NULL;

	stazione[P].size=0;
	stazione[S].size=0;
	stazione[D_C].size=0;

	stazione[P].ids=(int *)calloc(MAX_PIATTI,sizeof(int));
	stazione[S].ids=(int *)calloc(MAX_PIATTI,sizeof(int));
	stazione[D_C].ids=(int *)calloc(MAX_PIATTI,sizeof(int));

	FILE *fp=fopen("menu.txt", "r");

	menu=(struct linea_menu **) calloc(MAX_PIATTI,sizeof(struct linea_menu *));
	
	//questo lo ignoriamo perche' non e' una struttura, e' la' per awk
	if(fgets(linea, MAX_LINEA,fp)==NULL){
		perror("La prima linea di categorie non letta\n");
		exit(EXIT_FAILURE);
	}
	
	while(fgets(linea, MAX_LINEA,fp)!=NULL){
		nr_linee++;

		menu[nr_linee-1]=(struct linea_menu*)malloc(sizeof(struct linea_menu));

		tok=strtok(linea,",");
		menu[nr_linee-1]->id=readInt(tok);
		for(i=0;(tok = strtok(0, ",")) != 0;i++){
			switch(i){
				case 0:
					strcpy(menu[nr_linee-1]->tipo, tok);
					if(strcmp(tok,"Primo")==0){
						stazione[P].ids[stazione[P].size]=menu[nr_linee-1]->id;
						stazione[P].size++;
					}else if(strcmp(tok,"Secondo")==0){
						stazione[S].ids[stazione[S].size]=menu[nr_linee-1]->id;
						stazione[S].size++;
					}else if(strcmp(tok,"Caffe")==0 || strcmp(tok,"Dolce")==0){
						stazione[D_C].ids[stazione[D_C].size]=menu[nr_linee-1]->id;
						stazione[D_C].size++;
					}else printf("Tipo irriconoscibile\n");
					break;
				case 1:
					strcpy(menu[nr_linee-1]->titolo, tok);
					break;
				default:
					printf("ERRORE nella scrittura del menu\n");
					exit(EXIT_FAILURE);				
			}
		}
	}

	stazione[P].ids=realloc(stazione[P].ids,sizeof(int)*stazione[P].size);
	stazione[S].ids=realloc(stazione[S].ids,sizeof(int)*stazione[S].size);
	stazione[D_C].ids=realloc(stazione[D_C].ids,sizeof(int)*stazione[D_C].size);
	menu=(struct linea_menu **)realloc(menu,nr_linee*sizeof(struct linea_menu *));

	fclose(fp);
	fflush(NULL);
	return(menu);
}

void print_struct(struct linea_menu *linea_m){
    printf("%d, ",linea_m->id);
    printf("%s, ",linea_m->tipo);
    printf("%s",linea_m->titolo);
}


//le funzioni sotto sono necessarie coi' ci assicuriamo che una lettura del menu' sia stata fatta
int getSizeMenu(){
	if(menu==NULL)
		readMenu();
	return nr_linee;
}

int getSizeTipo(enum _station op_role){
	if(menu==NULL){
		readMenu();
	}
	return stazione[op_role].size;
}

//could make bubble sort
int getPosizioneSem(enum _station op_role, int id){
	int i;
	if(stazione[op_role].ids==NULL)
		readMenu();
	for(i=0;i<stazione[op_role].size && stazione[op_role].ids[i]!=id;i++);
	return i;
}

void freeMemory(){
	if(menu!=NULL){
		for(int i=0;i<nr_linee;i++)
	        free(menu[i]);
	    free(menu);

	    free(stazione[P].ids);
	    free(stazione[S].ids);
	    free(stazione[D_C].ids);
	}
}