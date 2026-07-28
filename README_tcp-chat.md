# TCP Chat — Server multi-client in C

Un server di chat TCP che gestisce **più client contemporaneamente** e ritrasmette
(*broadcast*) ogni messaggio a tutti i partecipanti collegati, insieme al client
per connettersi. Scritto in C puro, senza librerie esterne.

Progetto realizzato per approfondire la programmazione di rete e la gestione di
I/O concorrente su socket.

---

## Caratteristiche

- **Più client simultanei** gestiti da un unico processo, senza thread.
- **Broadcast** dei messaggi a tutti i client tranne il mittente.
- Gestione pulita di **connessioni e disconnessioni** (uno slot si libera quando
  un client si scollega).
- Codice conforme a **C11**, compilato senza warning con `-Wall -Wextra`.

---

## Scelta tecnica principale: `select()` invece dei thread

Per gestire tanti client insieme ci sono due strade classiche: creare un thread
per ogni client, oppure usare l'**I/O multiplexing** con `select()`.

Questo progetto usa `select()`: un solo processo monitora contemporaneamente il
socket di ascolto e tutti i socket dei client, e reagisce solo a quelli
effettivamente pronti a essere letti. Questo approccio è:

- **deterministico** — nessuna race condition, nessun bisogno di lock;
- **leggero** — niente overhead di creazione e scheduling dei thread;
- molto usato in contesti **embedded e mission-critical**, dove la prevedibilità
  conta più della massima velocità.

Il cuore del server è questo ciclo: si costruisce l'insieme dei descrittori da
osservare, `select()` blocca finché almeno uno è pronto, poi si distingue tra
"nuova connessione in arrivo" e "dati da un client già connesso".

---

## Struttura

```
.
├── common.h     # Costanti condivise (porta, dimensione buffer, max client)
├── server.c     # Server multi-client con select()
├── client.c     # Client che multiplexa tastiera e socket
├── Makefile     # Compilazione di entrambi
└── README.md
```

---

## Compilazione

```bash
make
```

Genera due eseguibili: `server` e `client`. Per pulire:

```bash
make clean
```

---

## Come provarlo

Servono più terminali sulla stessa macchina.

**Terminale 1 — avvia il server:**

```bash
./server
```

**Terminale 2 e 3 — avvia due client:**

```bash
./client 127.0.0.1
```

(`127.0.0.1` è l'indirizzo del server; in locale è il localhost. Se ometti
l'argomento, il client usa comunque il localhost.)

Scrivi un messaggio in un client e premi Invio: comparirà negli altri client
preceduto dall'identificativo del mittente, per esempio:

```
[Client 5]: Ciao a tutti!
```

---

## Possibili estensioni

- **Nickname**: far scegliere all'utente un nome invece del numero di socket.
- **Versione con thread**: reimplementare il server con un thread per client
  (`pthread`), per confrontare i due modelli di concorrenza.
- **Comandi**: aggiungere comandi tipo `/quit` o `/list` per elencare gli utenti.
- **`poll()` / `epoll()`**: sostituire `select()`, che ha un limite sul numero di
  descrittori, con alternative più scalabili.

---

## Concetti toccati

Socket TCP/IP · `bind` / `listen` / `accept` · I/O multiplexing con `select()` ·
gestione di più descrittori · protocollo applicativo minimale · programmazione
di sistema in C.
