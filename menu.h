//menu.h
#ifndef _MENU
#define _MENU

#define _NO_IPC_
#include "header_in_common.h" //da riguardare perche' non voglio tutte le librerie per sta roba

#define MAX_PIATTI 100 //il menu non puo' avere piu' di 100 piatti

#define MAX_TIPO 10
#define MAX_TITOLO ((MAX_LINEA)-(MAX_TIPO))

struct linea_menu{
	int id;
	char tipo[MAX_TIPO];
	char titolo[MAX_TITOLO];
};

struct categorie_cibo{
	int size;
	int *ids;
};



//globali
extern struct categorie_cibo stazione[NOF_WORKER_ROLES-1];
extern struct linea_menu** menu;
extern int nr_linee;

struct linea_menu** readMenu();
void print_struct(struct linea_menu *linea_m);
int getSizeMenu();
int getSizeTipo(enum _station op_role);

int getPosizioneSem(enum _station op_role, int id);

void freeMemory();


#endif