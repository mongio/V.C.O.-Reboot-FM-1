# V.C.O. Reboot 0.9 LAB • SuperPartner e Bravissimo
M-VAVE FM-1 • Identità FM-1_749000900 • versione sperimentale • 23 dicembre 2026

## Primo ascolto senza installazione
Apri [VCO_Reboot_FM1_0_9_Editor.html](dist/VCO_Reboot_FM1_0_9_Editor.html) in Chrome o Edge. Premi Do e lascia partire Beguine Piano. Seleziona un ritmo in A, poi premi B e scegli il secondo. Off in B lo esclude. Per confrontare Fox Trot con Swing prova 120 BPM. I due gruppi suddividono lo stesso quarto per quattro e per sei. I metri 3/4 e 4/4 coincidono di nuovo dopo dodici quarti. Le spie indicano l'inizio delle battute.
Per sentire Bravissimo da solo scegli Bravissimo Solo, applica il preset e premi un accordo. I tre pulsanti I, II, III e Monitor arpeggio agiscono sul manuale inferiore. In Partitura seleziona Classic per la logica di scansione 0.8 oppure Phrases per le linee separate e il nuovo ordine di registro. Classic mantiene le correzioni generali della 0.9. Per il confronto più chiaro lascia attive I e III e spegni II. Il cablaggio Bravissimo verso MS-20 può azzerare il monitor diretto. Usa Manuale per la prima prova.
La griglia Partitura mostra gli attacchi di A o B su 12 righe. Premi una casella per aggiungere o togliere il colpo. Basso alto seleziona la nota superiore e richiede un attacco di basso. L'arpeggio segue A. I due registri dei piatti condividono la stessa sorgente. La griglia cambia il motore nel browser. Esporta il banco JSON per conservarlo e riaprilo separatamente dalla scena. La griglia non riscrive il firmware incluso.

## Ascolto guidato di SuperPartner-09.wav (esempio separato, non incluso nel repository)
Sei passaggi sintetizzati dallo stesso sorgente DSP, 120 BPM, stereo 44,1 kHz, senza effetti esterni. Una sola normalizzazione. Stessi accordi di Do, Do, Fa, Sol, con rilascio scaglionato in Hold.
| Secondi | Cosa ascoltare |
|---|---|
| 0–4 | Fox Trot, sole percussioni |
| 4–8 | Bravissimo I e III, Classic |
| 8–12 | Le stesse colonne, Phrases |
| 12–16 | Beguine con basso, accordi e piano, senza percussioni |
| 16–20 | Samba con Accordion, ottoni e percussioni |
| 20–24 | Fox Trot e Swing insieme, con Bravissimo |

## Sul dispositivo
Build TEST non collaudata su un FM-1 fisico. Prima di ogni installazione conserva una copia completa dello strumento con M-Flasher e salva le scene. Il file HTML contiene lo stesso pacchetto della cartella dist. Non occorre installarlo per ascoltare la demo o usare l'editor. L'editor esegue il proprio DSP, non invia in tempo reale la griglia allo strumento.
Dal PR-110R premi ARP per entrare nel pannello. Se i livelli sono a zero gira PRESET fino a Beguine Piano o Fox Trot Trio. PLAY abilita il trasporto. Usa la tastiera inferiore o il canale MIDI 5. Il canale 3 resta sul manuale superiore. SELECT o EDIT scorrono le pagine. Pagina 1 per ritmo e tre livelli, 2 per Start, Bass, Add Percussion e secondo ritmo, 3 per timbro, dinamica Extra, stile accordo e K4 tempo globale 45–300 BPM. La pagina 9 include Arp design. WAIT indica l'attesa di un accordo. In Hold il rilascio non cancella l'accordo. Stop cancella la memoria del SuperPartner. Rilascia le note prima di ripartire.
Restano da verificare su hardware avvio, stabilità, carico audio, interazione con MS-20 e riverbero, salvataggi, ingressi MIDI e resa dei colpi. Questa build mantiene i canali MIDI del firmware 0.8. Note On a velocity zero rilascia. CC120 e CC123 sul firmware azionano ancora il silenzio globale. Nel browser CC123 rilascia le note MIDI del canale, CC120 è globale. Nessun nuovo CC proprietario. Non è una certificazione MIDI.

## Cosa sappiamo
Le combinazioni dei registri Extra Men, le funzioni LOW/DUET e le quattro ottave derivano dal manuale d'uso. Il brevetto descrive il principio del programmatore. Le maschere di base dei 15 ritmi sono quelle stimate nella 0.8. Phrases è una nuova ipotesi musicale. I colpi aggiuntivi si possono provare nel browser. Nessuna trascrizione certificata della ROM o confronto audio diretto con il PR-110R. Sono presenti cassa, rullante, piatto corto/lungo, bongo, campana e legnetti. I loro timbri restano approssimazioni. Sono stati corretti il generatore della campana, il trombone dipendente dal basso, gli inviluppi condivisi degli Extra Men e l'attacco Accordion. Le voci di basso e accordi sono condivise dai due ritmi. In caso di conflitto simultaneo sul basso ha priorità A.
- https://www.scribd.com/document/1035384103/owner-s-Professional-110-low
- https://patents.google.com/patent/US3832479A/en
- https://www.servicemanual.altervista.org/farfisa-service-manual.html — SuperPartner (Bravissimo), 25 pagine, da richiedere. Versione 255/257 di 7 pagine distinta.
- https://www.youtube.com/watch?v=jibjVEdbBGs — dimostrazione dichiarata Fox Trot, riferimento da confrontare, non usata come campione.

## Sorgenti e prove
Base mongio/V.C.O.-Reboot-FM-1 a142789f29a4bfe29ef15302cc6e35a6166348ae. Pubblicata su main come versione LAB il 25 dicembre 2026. La build usa DDM sintetica senza campioni privati. Il pacchetto sorgenti include dipendenze in vendor, termini MPL, schermate del simulatore, test e log. Per ricompilare da Linux x86_64 usa le istruzioni di BUILD-09.md. Il simulatore ha superato i test di navigazione e preset. Il test di clock verifica eventi contro le maschere interne, non contro lo strumento storico. I test C sono stati ripetuti con AddressSanitizer e UBSan, senza LeakSanitizer per incompatibilità dell'ambiente. Il rilevatore ha permesso di correggere uno shift su numeri negativi nella dipendenza fastmath.h. La stima temporale su PC non indica il carico della CPU FM-1.
