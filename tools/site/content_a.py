# Teksty poradnika: pl, en, de
C = {}

C["pl"] = dict(
name="Polski",
title="NosTale Client Studio",
lead="Nakładka na klienta NosTale 0.9.3 dla prywatnych serwerów: nowe okna, osiągnięcia, eventy, przymierzalnia, ankiety, panel admina i 8 języków. Wszystko ustawiasz w plikach tekstowych, bez programowania.",
nav=["Start","Instalacja","Klawisze","Okna","Pokaz i zrzuty","Dla właściciela serwera","Dlaczego tak","Problemy","Licencje"],
kbd_title="Wszystkie skróty klawiszowe",
kbd_note="Ten sam klawisz otwiera i zamyka okno. Każdy skrót zmienisz w pliku okna, w polu hotkey.",
k_rows=["Klawisze F","Shift + F","Klawiatura numeryczna","Akcje"],
actions=[("Alt+1 … 6","Umiejętności z okna klawiszy"),("Ctrl+1 … 8","Przedmioty z paska przedmiotów"),("Ctrl+K","Tryb kinowy (obrót kamery)"),("Ctrl+P","Zrzut ekranu z logo serwera"),("Ctrl+F12","Panel admina"),("Alt+F1 … F7","Sceny do zrzutów")],
start="""<p>NosTale Client Studio to plik <code>EWSF.EWS</code>, który gra wczytuje przy starcie. Nie zmienia plików gry. Dodaje własne okna, czyta pakiety i rozmawia z serwerem własnymi pakietami <code>rg_…</code>.</p>
<ul><li><b>Dla gracza:</b> statystyki, dziennik dropu, bestiariusz, przymierzalnia, pasek przedmiotów, klawisze umiejętności, koło fortuny, samouczek.</li>
<li><b>Dla serwera:</b> osiągnięcia, zadania dzienne, ranking, ankiety, eventy z odliczaniem, nagrody za logowanie, menedżer ulepszeń, perfekcja SP, zakłady, panel admina.</li>
<li><b>Dla pokazu:</b> tryb pokazu z przykładowymi danymi, gotowe sceny i zrzuty z logo.</li></ul>""",
install="""<ol><li>Zrób kopię oryginalnego pliku <code>EWSF.EWS</code> z folderu gry, np. jako <code>EWSF_ORYGINAL.EWS</code>.</li>
<li>Skopiuj do folderu gry: <code>EWSF.EWS</code>, <code>RGMod.ini</code> oraz foldery <code>RGWindows</code>, <code>RGData</code> i <code>RGLang</code>.</li>
<li>Uruchom grę normalnie. Okna wczytują się same, a F10 otwiera ustawienia.</li>
<li>Żeby wrócić do czystej gry, przywróć oryginalny <code>EWSF.EWS</code>.</li></ol>
<p>Nazwy przedmiotów, potworów, misji i map nie są dołączone, bo należą do wydawcy gry. Robi je skrypt <code>tools/data/make_rgdata.py</code> z plików Twojego własnego klienta.</p>""",
windows="Okna i co robią",
win_note="Okna oznaczone jako „samo” pokazują się automatycznie, gdy jest powód: grupa, buff, event, osiągnięcie, mapa.",
auto="samo",
show="""<ol><li>F10 → zakładka <b>Pokaz</b> → <b>Pokaz: włącz</b>. Wszystkie okna dostają przykładowe dane z <code>RGData\\demo.json</code>.</li>
<li>Wybierz scenę (Alt+F1 … F7). Scena chowa inne okna i rozkłada swoje na ekranie (<code>RGData\\scenes.json</code>).</li>
<li>Ctrl+P zapisuje zrzut z nazwą serwera i datą w folderze <code>Zrzuty</code>. Logo dodasz jako <code>RGData\\logo.png</code>.</li></ol>
<p>W trybie pokazu Twój układ okien się nie zapisuje. Po wyłączeniu wszystko wraca na swoje miejsce.</p>""",
owner_files=[("RGWindows\\*.json","Każde okno to jeden plik. Zmiana zapisana w pliku działa w grze po sekundzie."),("RGData\\achievements.json","Osiągnięcia i zadania dzienne liczone w grze."),("RGData\\events.json","Plan eventów na tydzień."),("RGData\\login_rewards.json","Nagrody za kolejne dni logowania."),("RGData\\wheel.json","Pola koła fortuny."),("RGData\\upgrades.json","Szanse i koszty ulepszeń do kalkulatora."),("RGData\\descriptions.json","Własne opisy przedmiotów pod myszką."),("RGData\\themes.json","Motywy okien (np. święta ze śniegiem)."),("RGData\\tutorial.json","Kroki samouczka."),("RGLang\\*.json","Tłumaczenia okien i porady."),("RGMod.ini","Język, motyw, Discord, nazwa serwera na zrzutach.")],
owner_more="""<h3>Pakiety serwera</h3><p>Wszystko, co liczy serwer, przychodzi pakietami <code>rg_…</code>: osiągnięcia, ranking, ankiety, eventy, koło fortuny, ulepszenia. Pełna lista z przykładami jest w <code>docs/SERVER-PACKETS.md</code>, a kod przykładowy dla emulatora w C# w <code>docs/SERVER-ACHIEVEMENTS.md</code>. Każde okno ma zakładkę <b>Test</b>, która udaje odpowiedzi serwera.</p>
<h3>Status w Discordzie</h3><p>Utwórz aplikację na stronie Discord Developer Portal, dodaj obrazek <code>logo</code> i wpisz jej numer w <code>RGMod.ini</code>, sekcja <code>[discord]</code>, pole <code>app_id</code>.</p>
<h3>Generator okien</h3><p>Generator w przeglądarce pokazuje podgląd każdego okna i zapisuje gotowy plik JSON do folderu <code>RGWindows</code>.</p>""",
why=[("Wynik zawsze liczy serwer","Klient pokazuje okna i animacje, ale nagrody, losowania i ulepszenia rozstrzyga serwer. Podrobiony mod nie da graczowi przewagi."),
("Okna w plikach JSON","Nowe okno to plik tekstowy, a nie nowa wersja programu. Właściciel serwera zmienia wygląd bez programisty i bez restartu gry."),
("Pakiety rg_…","Gra bez moda pomija nieznane pakiety, więc serwer może je wysyłać każdemu. Gracze bez moda grają normalnie."),
("Bez plików wydawcy w paczce","Nazwy i grafiki należą do wydawcy gry. Robimy je z klienta gracza, dlatego paczki nie trzeba niczego z tych rzeczy rozpowszechniać."),
("Układ na postać","Wojownik i mag potrzebują innych klawiszy i okien, więc każda postać pamięta swoje."),
("Przymierzalnia tylko u Ciebie","Wygląd zmienia się na Twoim ekranie. Prawdziwą zmianę u wszystkich robi serwer, więc nie da się nią oszukać.")],
faq=[("Gra nie startuje albo zacina się przy wyborze serwera","Przywróć oryginalny EWSF.EWS i wyślij plik RGMod.log z folderu gry."),
("Okno jest puste","Brakuje danych z serwera. Włącz tryb pokazu albo kliknij przyciski w zakładce Test."),
("Dziwne litery w niektórych językach","Polski klient może nie mieć w czcionce części liter francuskich i tureckich. Czeski, niemiecki i angielski wyglądają dobrze."),
("Zrzut ekranu jest czarny","Graj w oknie zamiast na pełnym ekranie."),
("Discord nie pokazuje statusu","Sprawdź app_id w RGMod.ini i czy Discord jest włączony na tym samym komputerze.")],
lic="""<p>Kod jest na licencji MIT. Korzysta z projektów: NosTaleSDK (ApourtArtt), NosSDK, WidgetKit i ControllerSupport (bazizyon) oraz nlohmann/json, wszystkie na licencji MIT. Ich licencje są w folderze <code>third_party</code>.</p>
<p>NosTale jest znakiem towarowym i własnością swojego wydawcy. Ten projekt nie jest z nim powiązany i nie zawiera plików gry.</p>""",
foot="NosTale Client Studio · wersja 0.9.0 · dokumentacja",
)

C["en"] = dict(
name="English",
title="NosTale Client Studio",
lead="An overlay for the NosTale 0.9.3 client for private servers: new windows, achievements, events, fitting room, polls, admin panel and 8 languages. Everything is set up in text files, no programming needed.",
nav=["Start","Installation","Hotkeys","Windows","Showcase & screenshots","For server owners","Why it works this way","Troubleshooting","Licences"],
kbd_title="All hotkeys",
kbd_note="The same key opens and closes a window. You can change any hotkey in the window file, field hotkey.",
k_rows=["F keys","Shift + F","Numeric keypad","Actions"],
actions=[("Alt+1 … 6","Skills from the skill keys window"),("Ctrl+1 … 8","Items from the item bar"),("Ctrl+K","Cinema mode (camera rotation)"),("Ctrl+P","Screenshot with server logo"),("Ctrl+F12","Admin panel"),("Alt+F1 … F7","Screenshot scenes")],
start="""<p>NosTale Client Studio is a file called <code>EWSF.EWS</code> that the game loads at start. It does not change game files. It adds its own windows, reads packets and talks to the server with its own <code>rg_…</code> packets.</p>
<ul><li><b>For players:</b> statistics, loot log, bestiary, fitting room, item bar, skill keys, wheel of fortune, tutorial.</li>
<li><b>For the server:</b> achievements, daily tasks, ranking, polls, events with countdown, login rewards, upgrade manager, SP perfection, betting, admin panel.</li>
<li><b>For showcases:</b> showcase mode with sample data, ready scenes and screenshots with your logo.</li></ul>""",
install="""<ol><li>Back up the original <code>EWSF.EWS</code> from the game folder, e.g. as <code>EWSF_ORYGINAL.EWS</code>.</li>
<li>Copy into the game folder: <code>EWSF.EWS</code>, <code>RGMod.ini</code> and the folders <code>RGWindows</code>, <code>RGData</code> and <code>RGLang</code>.</li>
<li>Start the game as usual. Windows load by themselves and F10 opens the settings.</li>
<li>To go back to the clean game, restore the original <code>EWSF.EWS</code>.</li></ol>
<p>Item, monster, quest and map names are not included because they belong to the game publisher. The script <code>tools/data/make_rgdata.py</code> builds them from your own client files.</p>""",
windows="Windows and what they do",
win_note="Windows marked “auto” appear by themselves when there is a reason: party, buff, event, achievement, map change.",
auto="auto",
show="""<ol><li>F10 → <b>Showcase</b> tab → <b>Showcase: on</b>. Every window gets sample data from <code>RGData\\demo.json</code>.</li>
<li>Pick a scene (Alt+F1 … F7). It hides other windows and lays out its own on screen (<code>RGData\\scenes.json</code>).</li>
<li>Ctrl+P saves a screenshot with the server name and date in the <code>Zrzuty</code> folder. Add a logo as <code>RGData\\logo.png</code>.</li></ol>
<p>In showcase mode your own window layout is not saved. When you switch it off everything goes back.</p>""",
owner_files=[("RGWindows\\*.json","One file per window. A saved change shows up in game within a second."),("RGData\\achievements.json","Achievements and daily tasks counted in game."),("RGData\\events.json","Weekly event schedule."),("RGData\\login_rewards.json","Rewards for consecutive login days."),("RGData\\wheel.json","Wheel of fortune fields."),("RGData\\upgrades.json","Upgrade chances and costs for the calculator."),("RGData\\descriptions.json","Custom item descriptions on hover."),("RGData\\themes.json","Window themes (e.g. Christmas with snow)."),("RGData\\tutorial.json","Tutorial steps."),("RGLang\\*.json","Window translations and tips."),("RGMod.ini","Language, theme, Discord, server name on screenshots.")],
owner_more="""<h3>Server packets</h3><p>Everything the server decides arrives as <code>rg_…</code> packets: achievements, ranking, polls, events, wheel of fortune, upgrades. The full list with examples is in <code>docs/SERVER-PACKETS.md</code>, sample C# emulator code in <code>docs/SERVER-ACHIEVEMENTS.md</code>. Every window has a <b>Test</b> tab that fakes server replies.</p>
<h3>Discord status</h3><p>Create an application in the Discord Developer Portal, add an image called <code>logo</code> and put its ID into <code>RGMod.ini</code>, section <code>[discord]</code>, field <code>app_id</code>.</p>
<h3>Window generator</h3><p>The browser generator previews every window and saves a ready JSON file for the <code>RGWindows</code> folder.</p>""",
why=[("The server always decides","The client shows windows and animations, but rewards, draws and upgrades are decided by the server. A tampered mod gives no advantage."),
("Windows in JSON files","A new window is a text file, not a new program version. Server owners change the look without a programmer and without restarting the game."),
("rg_… packets","The game without the mod ignores unknown packets, so the server can send them to everyone. Players without the mod play normally."),
("No publisher files in the package","Names and graphics belong to the game publisher. We build them from the player's own client, so the package does not need to distribute any of them."),
("Layout per character","A warrior and a mage need different keys and windows, so each character keeps its own."),
("Fitting room only for you","The look changes on your screen only. The real change for everyone is done by the server, so it cannot be abused.")],
faq=[("The game does not start or freezes at server selection","Restore the original EWSF.EWS and send the RGMod.log file from the game folder."),
("A window is empty","Server data is missing. Turn on showcase mode or use the buttons in the Test tab."),
("Odd letters in some languages","A Polish client may lack some French and Turkish letters in its font. Czech, German and English look fine."),
("The screenshot is black","Play in windowed mode instead of full screen."),
("Discord shows no status","Check app_id in RGMod.ini and that Discord runs on the same computer.")],
lic="""<p>The code is MIT licensed. It uses NosTaleSDK (ApourtArtt), NosSDK, WidgetKit and ControllerSupport (bazizyon) and nlohmann/json, all MIT licensed. Their licences are in the <code>third_party</code> folder.</p>
<p>NosTale is a trademark and property of its publisher. This project is not affiliated with it and contains no game files.</p>""",
foot="NosTale Client Studio · version 0.9.0 · documentation",
)

C["de"] = dict(
name="Deutsch",
title="NosTale Client Studio",
lead="Ein Overlay für den NosTale-0.9.3-Client für private Server: neue Fenster, Erfolge, Events, Umkleide, Umfragen, Admin-Panel und 8 Sprachen. Alles wird in Textdateien eingestellt, ohne Programmieren.",
nav=["Start","Installation","Tasten","Fenster","Vorschau & Screenshots","Für Serverbetreiber","Warum so","Probleme","Lizenzen"],
kbd_title="Alle Tastenkürzel",
kbd_note="Dieselbe Taste öffnet und schließt ein Fenster. Jedes Kürzel änderst du in der Fensterdatei im Feld hotkey.",
k_rows=["F-Tasten","Umschalt + F","Ziffernblock","Aktionen"],
actions=[("Alt+1 … 6","Skills aus dem Skill-Tasten-Fenster"),("Strg+1 … 8","Items aus der Item-Leiste"),("Strg+K","Kinomodus (Kamera dreht sich)"),("Strg+P","Screenshot mit Server-Logo"),("Strg+F12","Admin-Panel"),("Alt+F1 … F7","Szenen für Screenshots")],
start="""<p>NosTale Client Studio ist die Datei <code>EWSF.EWS</code>, die das Spiel beim Start lädt. Spieldateien werden nicht verändert. Es fügt eigene Fenster hinzu, liest Pakete und spricht mit dem Server über eigene <code>rg_…</code>-Pakete.</p>
<ul><li><b>Für Spieler:</b> Statistik, Beute-Log, Bestiarium, Umkleide, Item-Leiste, Skill-Tasten, Glücksrad, Tutorial.</li>
<li><b>Für den Server:</b> Erfolge, Tagesaufgaben, Rangliste, Umfragen, Events mit Countdown, Login-Belohnungen, Verbesserungs-Manager, SP-Perfektion, Wetten, Admin-Panel.</li>
<li><b>Für Präsentationen:</b> Vorschaumodus mit Beispieldaten, fertige Szenen und Screenshots mit Logo.</li></ul>""",
install="""<ol><li>Sichere die originale <code>EWSF.EWS</code> aus dem Spielordner, z. B. als <code>EWSF_ORYGINAL.EWS</code>.</li>
<li>Kopiere in den Spielordner: <code>EWSF.EWS</code>, <code>RGMod.ini</code> und die Ordner <code>RGWindows</code>, <code>RGData</code> und <code>RGLang</code>.</li>
<li>Starte das Spiel wie gewohnt. Die Fenster laden sich selbst, F10 öffnet die Einstellungen.</li>
<li>Zurück zum normalen Spiel: originale <code>EWSF.EWS</code> wiederherstellen.</li></ol>
<p>Namen von Items, Monstern, Quests und Karten sind nicht enthalten, weil sie dem Publisher gehören. Das Skript <code>tools/data/make_rgdata.py</code> erstellt sie aus deinem eigenen Client.</p>""",
windows="Fenster und ihre Aufgaben",
win_note="Fenster mit „auto“ erscheinen von selbst, wenn es einen Anlass gibt: Gruppe, Buff, Event, Erfolg, Kartenwechsel.",
auto="auto",
show="""<ol><li>F10 → Reiter <b>Vorschau</b> → <b>Vorschau: an</b>. Alle Fenster bekommen Beispieldaten aus <code>RGData\\demo.json</code>.</li>
<li>Wähle eine Szene (Alt+F1 … F7). Sie blendet andere Fenster aus und ordnet ihre eigenen an (<code>RGData\\scenes.json</code>).</li>
<li>Strg+P speichert einen Screenshot mit Servername und Datum im Ordner <code>Zrzuty</code>. Ein Logo legst du als <code>RGData\\logo.png</code> ab.</li></ol>
<p>Im Vorschaumodus wird deine Fensteranordnung nicht gespeichert. Nach dem Ausschalten ist alles wie vorher.</p>""",
owner_files=[("RGWindows\\*.json","Eine Datei pro Fenster. Gespeicherte Änderungen wirken nach einer Sekunde im Spiel."),("RGData\\achievements.json","Erfolge und Tagesaufgaben, im Spiel gezählt."),("RGData\\events.json","Wöchentlicher Eventplan."),("RGData\\login_rewards.json","Belohnungen für aufeinanderfolgende Login-Tage."),("RGData\\wheel.json","Felder des Glücksrads."),("RGData\\upgrades.json","Chancen und Kosten für den Rechner."),("RGData\\descriptions.json","Eigene Item-Beschreibungen unter der Maus."),("RGData\\themes.json","Fenster-Themen (z. B. Weihnachten mit Schnee)."),("RGData\\tutorial.json","Tutorial-Schritte."),("RGLang\\*.json","Übersetzungen und Tipps."),("RGMod.ini","Sprache, Thema, Discord, Servername auf Screenshots.")],
owner_more="""<h3>Server-Pakete</h3><p>Alles, was der Server entscheidet, kommt als <code>rg_…</code>-Paket: Erfolge, Rangliste, Umfragen, Events, Glücksrad, Verbesserungen. Die vollständige Liste mit Beispielen steht in <code>docs/SERVER-PACKETS.md</code>, C#-Beispielcode für den Emulator in <code>docs/SERVER-ACHIEVEMENTS.md</code>. Jedes Fenster hat einen Reiter <b>Test</b>, der Serverantworten simuliert.</p>
<h3>Discord-Status</h3><p>Lege im Discord Developer Portal eine Anwendung an, füge ein Bild namens <code>logo</code> hinzu und trage ihre ID in <code>RGMod.ini</code>, Abschnitt <code>[discord]</code>, Feld <code>app_id</code> ein.</p>
<h3>Fenster-Generator</h3><p>Der Browser-Generator zeigt jedes Fenster in der Vorschau und speichert eine fertige JSON-Datei für den Ordner <code>RGWindows</code>.</p>""",
why=[("Der Server entscheidet immer","Der Client zeigt Fenster und Animationen, aber Belohnungen, Ziehungen und Verbesserungen entscheidet der Server. Ein manipulierter Mod bringt keinen Vorteil."),
("Fenster als JSON-Dateien","Ein neues Fenster ist eine Textdatei, keine neue Programmversion. Betreiber ändern das Aussehen ohne Programmierer und ohne Neustart."),
("rg_…-Pakete","Das Spiel ohne Mod ignoriert unbekannte Pakete, der Server kann sie also an alle senden. Spieler ohne Mod spielen normal."),
("Keine Publisher-Dateien im Paket","Namen und Grafiken gehören dem Publisher. Wir erzeugen sie aus dem Client des Spielers, deshalb muss das Paket nichts davon verbreiten."),
("Anordnung pro Charakter","Krieger und Magier brauchen andere Tasten und Fenster, darum merkt sich jeder Charakter seine eigenen."),
("Umkleide nur bei dir","Das Aussehen ändert sich nur auf deinem Bildschirm. Die echte Änderung für alle macht der Server, Missbrauch ist nicht möglich.")],
faq=[("Das Spiel startet nicht oder hängt bei der Serverauswahl","Originale EWSF.EWS wiederherstellen und die Datei RGMod.log aus dem Spielordner schicken."),
("Ein Fenster ist leer","Serverdaten fehlen. Vorschaumodus einschalten oder die Knöpfe im Reiter Test nutzen."),
("Seltsame Buchstaben in manchen Sprachen","Ein polnischer Client hat evtl. nicht alle französischen und türkischen Zeichen. Tschechisch, Deutsch und Englisch sehen gut aus."),
("Der Screenshot ist schwarz","Im Fenstermodus statt im Vollbild spielen."),
("Discord zeigt keinen Status","app_id in RGMod.ini prüfen und ob Discord auf demselben Rechner läuft.")],
lic="""<p>Der Code steht unter der MIT-Lizenz. Er nutzt NosTaleSDK (ApourtArtt), NosSDK, WidgetKit und ControllerSupport (bazizyon) sowie nlohmann/json, alle unter MIT. Ihre Lizenzen liegen im Ordner <code>third_party</code>.</p>
<p>NosTale ist eine Marke und Eigentum seines Publishers. Dieses Projekt ist nicht mit ihm verbunden und enthält keine Spieldateien.</p>""",
foot="NosTale Client Studio · Version 0.9.0 · Dokumentation",
)
