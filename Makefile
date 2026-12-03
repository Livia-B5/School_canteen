CC=gcc
CFLAGS= -I. -Wvla -Wextra -Werror -fsanitize=address

targets: utente operatore responsabile

responsabile: responsabile.o responsabile_funct.o config_values.o menu.o common_functions.o
	$(CC) -o responsabile -g responsabile.o responsabile_funct.o config_values.o menu.o semafori.o common_functions.o
	
responsabile.o: responsabile.c responsabile.h header_in_common.h menu.h  semafori.h  config_files.h
	$(CC) -c -g responsabile.c -o responsabile.o

responsabile_funct.o: responsabile_funct.c responsabile.h header_in_common.h menu.h  semafori.h  config_files.h
	$(CC) -c -g responsabile_funct.c
	
operatore: operatore.o operatore_funct.o menu.o semafori.o common_functions.o
	$(CC) -o operatore -g operatore.o operatore_funct.o menu.o semafori.o common_functions.o

utente: utente.o utente_funct.o menu.o semafori.o common_functions.o
	$(CC) -o utente -g utente.o utente_funct.o menu.o semafori.o common_functions.o

operatore.o: operatore.c operatore.h header_in_common.h menu.h  semafori.h 
	$(CC) -c -g operatore.c

operatore_funct.o: operatore_funct.c operatore.h header_in_common.h menu.h  semafori.h 
	$(CC) -c -g operatore_funct.c

utente.o: utente.c utente.h header_in_common.h menu.h  semafori.h 
	$(CC) -c -g utente.c

utente_funct.o: utente_funct.c utente.h header_in_common.h menu.h  semafori.h 
	$(CC) -c -g utente_funct.c

menu.o: menu.c menu.h header_in_common.h
	$(CC) -c -g menu.c

config_values.o: config_files.c config_files.h header_in_common.h
	$(CC) -c -g config_files.c -o config_values.o

common_functions.o: common_functions.c header_in_common.h
	$(CC) -c -g common_functions.c

semafori.o: semafori.c semafori.h
	$(CC) -c -g semafori.c
clean:
	rm -f *.o utente operatore responsabile



