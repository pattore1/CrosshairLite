# Crosshair Lite

Piccola utility per Windows x64 che riunisce un mirino overlay, la selezione delle modalità video disponibili e i controlli di saturazione colore.

## Scaricare il progetto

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
   cl /nologo /std:c++17 /EHsc /O2 "Crosshair lite.cpp" /FeCrosshairLite.exe /link /SUBSYSTEM:WINDOWS
   ```

4. Avvia `CrosshairLite.exe` dalla cartella di compilazione.

## Utilizzo

- **F8** — attiva o disattiva il mirino.
- **F9** — mostra o nasconde il pannello.
- **F10** — attiva o disattiva il preset di saturazione.
- L'icona nell'area di notifica permette di riaprire il pannello o uscire dal programma.
- Il menu delle risoluzioni mostra separatamente le modalità rilevate come personalizzate e quelle standard di Windows. La disponibilità dipende da Windows e dal driver video; il programma non crea nuove modalità personalizzate nel pannello NVIDIA o AMD.
- La configurazione viene salvata in `wintoollite.ini` accanto all'eseguibile.

Prima di applicare una modalità video, verifica che sia supportata dal monitor. L'opzione **Ripristina** riporta alla modalità presente all'avvio del programma.
