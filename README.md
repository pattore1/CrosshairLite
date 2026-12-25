# Crosshair Lite

Piccola utility per Windows x64 che riunisce un mirino overlay, la selezione delle modalità video disponibili e i controlli di saturazione colore.

## Scaricare e installare

Scarica l'installer per Windows x64 dalla pagina delle release:
[CrosshairLite-Setup.exe](https://github.com/pattore1/CrosshairLite/releases/latest/download/CrosshairLite-Setup.exe).
Durante l'installazione puoi scegliere la cartella di destinazione; quella predefinita è
`%LOCALAPPDATA%\Programs\CrosshairLite`. Puoi anche creare collegamenti nel menu Start
e sul desktop.

L'applicazione e i suoi dati rimangono nella cartella scelta: `wintoollite.ini` viene
creato accanto a `CrosshairLite.exe`. Se scegli una cartella diversa, assicurati che
il tuo utente abbia i permessi di scrittura su quella cartella.

Quando pubblichi una release GitHub per un tag versione `v*`, GitHub Actions compila
e allega automaticamente l'installer a quella release.

## Scaricare il codice sorgente

Per scaricare il codice sorgente senza Git:

1. Apri la pagina del progetto su GitHub: <https://github.com/pattore1/CrosshairLite>
2. Seleziona **Code** → **Download ZIP**.
3. Estrai lo ZIP in una cartella a tua scelta.

In alternativa, da un terminale con Git:

```powershell
git clone https://github.com/pattore1/CrosshairLite.git
cd CrosshairLite
```

## Requisiti

- Windows a 64 bit.
- Visual Studio 2022 Build Tools o Visual Studio con il workload **Desktop development with C++**.

Il programma usa le API Win32 e non richiede SDK o librerie di terze parti aggiuntive. Le funzioni specifiche di NVIDIA e AMD dipendono dai driver installati.

## Compilare ed eseguire

1. Apri **x64 Native Tools Command Prompt for VS 2022**.
2. Spostati nella cartella che contiene `Crosshair lite.cpp`:

   ```bat
   cd /d "C:\percorso\alla\cartella\CrosshairLite"
   ```

3. Compila:

   ```bat
   rc /nologo /fo CrosshairLite.res assets\CrosshairLite.rc
   cl /nologo /std:c++17 /EHsc /O2 "Crosshair lite.cpp" CrosshairLite.res /Fe:CrosshairLite.exe /link /SUBSYSTEM:WINDOWS
   ```

4. Avvia `CrosshairLite.exe` dalla cartella di compilazione.

L'icona incorporata e la grafica vettoriale sono generate da `assets\generate_icon.py`.
Per rigenerare entrambi i file, esegui `python assets\generate_icon.py`.

## Utilizzo

- **F8** — attiva o disattiva il mirino.
- **F9** — mostra o nasconde il pannello.
- **F10** — attiva o disattiva il preset di saturazione.
- Il pulsante nel pannello alterna il tema chiaro e quello scuro; la scelta viene ricordata. L'interfaccia non usa animazioni.
- La finestra ha dimensioni fisse per mantenere allineati i controlli; all'avvio si apre nella dimensione compatta predefinita.
- **Salva Configurazione** salva le preferenze; **Reimposta** ripristina i valori predefiniti dell'app senza cambiare la risoluzione del monitor.
- L'icona nell'area di notifica permette di riaprire il pannello o uscire dal programma.
- Il menu separa le risoluzioni standard di Windows da quelle personalizzate: NVIDIA usa l'elenco custom di NVAPI e AMD le timing override ADL. La modalità attualmente attiva viene mantenuta nel menu se manca dagli altri elenchi; le modalità raw non compatibili con il monitor sono escluse.
- La configurazione viene salvata in `wintoollite.ini` accanto all'eseguibile.

Prima di applicare una modalità video, verifica che sia supportata dal monitor. L'opzione **Ripristina** riporta alla modalità presente all'avvio del programma.
