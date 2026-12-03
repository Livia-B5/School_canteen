# Servizio_Mensa_OasidelGolfo
Si intende simulare il funzionamento di una mensa studentesca/aziendale. A tal fine sono presenti i seguenti processi e risorse: cassa di pagamento, stazioni di distribuzione cibo, tavoli, bancone del caffe`, cassiere, operatori e responsabile mensa, studente/utente

Da terminale di un sistema UNIX, aprire il folder con tutti i file del progetto ( 'esempio: `cd /path_where_file_was_downloaded/School_canteen`)

  ## Istruzioni di build
Per costruire il progetto, usare il comando `make`
Usare questo comando se si modificano i file sorgente .c oppure .h

## Istruzioni per lanciare l'eseguibile
`./responsabile`

### Istruzioni per eliminare i file oggetto
`make clean`

---

#### Parametri dei file config

**config_values**:
- `NOF_WORKERS` : numero di processi operatore da creare
- `NOF_WK_SEATS_*` : numero massimo di operatori che possono lavorare simultaneamente in una determinata stazione
- `NOF_PAUSE` : numero di pause permesse per operatore (max 3 al giorno, ma il valore si puo' cambiare)
- `NOF_USERS` : numero di processi utente da creare
- `N_NANO_SECS` : durata di 1 minuto nella simulazione ($10^{-2}ns$ funziona bene)
- `PRICE_*` : prezzo dei piatti in una determinata stazione
- `TIME_EXTREMES_*` : i limiti in forma di % del tempo che possono usare gli operatori di quella stazione per rispondere agli utenti se il piatto c'e' o meno e servirlo
- `AVG_SRVC_*` : il tempo standard (in minuti) in cui un operatore di quella stazione dovrebbe rispondere all'utente
- `NOF_TABLE_SEATS` - i posti dove si possono sedere gli utenti per mangiare
- `length_day` : tempo in ore che dura una giornata/turno di lavoro
- `length_break` : tempo in min della durata della pausa di un operatore

**config_timout**:
- `SIM_DURATION` : durata simulazione, espressa in giorni

**config_overload**:
- `OVERLOAD_THRESHOLD` : numero di processi rimasti in coda dopo una giornata per la quale avviene terminazione della simulazione

---

#### Possibili cambiamenti futuri
Se si vogliono aggiungere piu' stazioni: l'ultima stazione e' stata considerata una dove gli operatori non possono lavorare (tables per gli utenti), la penultima la cassa dove non si distribuisce del cibo, le altre stazioni per la distribuzione cibo. Se si vuole aggiungere stazioni dell'ultima categoria, dovremmo solo aggiungere delle keys per le messege queues e semafori e far si che il responsabile li crei e elimini, ma il progetto funzionerebbe nello stesso modo.
