# Teksty poradnika: fr, es, it
C = {}

C["fr"] = dict(
name="Français",
title="NosTale Client Studio",
lead="Une surcouche pour le client NosTale 0.9.3 des serveurs privés : nouvelles fenêtres, succès, événements, cabine d'essayage, sondages, panneau admin et 8 langues. Tout se règle dans des fichiers texte, sans programmer.",
nav=["Début","Installation","Raccourcis","Fenêtres","Vitrine et captures","Pour les admins de serveur","Pourquoi ainsi","Problèmes","Licences"],
kbd_title="Tous les raccourcis",
kbd_note="La même touche ouvre et ferme une fenêtre. Chaque raccourci se change dans le fichier de la fenêtre, champ hotkey.",
k_rows=["Touches F","Maj + F","Pavé numérique","Actions"],
actions=[("Alt+1 … 6","Compétences de la fenêtre des touches"),("Ctrl+1 … 8","Objets de la barre d'objets"),("Ctrl+K","Mode cinéma (rotation de la caméra)"),("Ctrl+P","Capture avec le logo du serveur"),("Ctrl+F12","Panneau admin"),("Alt+F1 … F7","Scènes pour captures")],
start="""<p>NosTale Client Studio est le fichier <code>EWSF.EWS</code> que le jeu charge au démarrage. Il ne modifie pas les fichiers du jeu. Il ajoute ses propres fenêtres, lit les paquets et parle au serveur avec ses paquets <code>rg_…</code>.</p>
<ul><li><b>Pour les joueurs :</b> statistiques, journal du butin, bestiaire, cabine d'essayage, barre d'objets, touches de compétences, roue de la fortune, tutoriel.</li>
<li><b>Pour le serveur :</b> succès, tâches quotidiennes, classement, sondages, événements avec compte à rebours, récompenses de connexion, gestionnaire d'améliorations, perfection SP, paris, panneau admin.</li>
<li><b>Pour les présentations :</b> mode vitrine avec données d'exemple, scènes prêtes et captures avec logo.</li></ul>""",
install="""<ol><li>Sauvegarde le fichier original <code>EWSF.EWS</code> du dossier du jeu, par ex. en <code>EWSF_ORYGINAL.EWS</code>.</li>
<li>Copie dans le dossier du jeu : <code>EWSF.EWS</code>, <code>RGMod.ini</code> et les dossiers <code>RGWindows</code>, <code>RGData</code> et <code>RGLang</code>.</li>
<li>Lance le jeu normalement. Les fenêtres se chargent seules, F10 ouvre les réglages.</li>
<li>Pour revenir au jeu d'origine, remets le <code>EWSF.EWS</code> original.</li></ol>
<p>Les noms d'objets, monstres, quêtes et cartes ne sont pas fournis, car ils appartiennent à l'éditeur du jeu. Le script <code>tools/data/make_rgdata.py</code> les crée à partir de ton propre client.</p>""",
windows="Les fenêtres et leur rôle",
win_note="Les fenêtres marquées « auto » s'affichent seules quand il y a une raison : groupe, buff, événement, succès, changement de carte.",
auto="auto",
show="""<ol><li>F10 → onglet <b>Vitrine</b> → <b>Vitrine : on</b>. Toutes les fenêtres reçoivent des données d'exemple de <code>RGData\\demo.json</code>.</li>
<li>Choisis une scène (Alt+F1 … F7). Elle masque les autres fenêtres et dispose les siennes (<code>RGData\\scenes.json</code>).</li>
<li>Ctrl+P enregistre une capture avec le nom du serveur et la date dans le dossier <code>Zrzuty</code>. Ajoute un logo en <code>RGData\\logo.png</code>.</li></ol>
<p>En mode vitrine, ta disposition des fenêtres n'est pas enregistrée. Une fois désactivé, tout revient comme avant.</p>""",
owner_files=[("RGWindows\\*.json","Un fichier par fenêtre. Une modification enregistrée apparaît en jeu en une seconde."),("RGData\\achievements.json","Succès et tâches quotidiennes comptés en jeu."),("RGData\\events.json","Planning hebdomadaire des événements."),("RGData\\login_rewards.json","Récompenses des jours de connexion."),("RGData\\wheel.json","Cases de la roue de la fortune."),("RGData\\upgrades.json","Chances et coûts pour le calculateur."),("RGData\\descriptions.json","Descriptions d'objets au survol."),("RGData\\themes.json","Thèmes des fenêtres (ex. Noël avec neige)."),("RGData\\tutorial.json","Étapes du tutoriel."),("RGLang\\*.json","Traductions et astuces."),("RGMod.ini","Langue, thème, Discord, nom du serveur sur les captures.")],
owner_more="""<h3>Paquets du serveur</h3><p>Tout ce que décide le serveur arrive en paquets <code>rg_…</code> : succès, classement, sondages, événements, roue, améliorations. La liste complète avec exemples est dans <code>docs/SERVER-PACKETS.md</code>, un exemple de code C# pour l'émulateur dans <code>docs/SERVER-ACHIEVEMENTS.md</code>. Chaque fenêtre a un onglet <b>Test</b> qui simule les réponses du serveur.</p>
<h3>Statut Discord</h3><p>Crée une application dans le Discord Developer Portal, ajoute une image nommée <code>logo</code> et mets son ID dans <code>RGMod.ini</code>, section <code>[discord]</code>, champ <code>app_id</code>.</p>
<h3>Générateur de fenêtres</h3><p>Le générateur dans le navigateur prévisualise chaque fenêtre et enregistre un fichier JSON prêt pour le dossier <code>RGWindows</code>.</p>""",
why=[("Le serveur décide toujours","Le client montre fenêtres et animations, mais récompenses, tirages et améliorations sont décidés par le serveur. Un mod modifié ne donne aucun avantage."),
("Fenêtres en fichiers JSON","Une nouvelle fenêtre est un fichier texte, pas une nouvelle version du programme. L'admin change l'apparence sans programmeur ni redémarrage."),
("Paquets rg_…","Le jeu sans mod ignore les paquets inconnus, le serveur peut donc les envoyer à tous. Les joueurs sans mod jouent normalement."),
("Aucun fichier de l'éditeur dans le paquet","Noms et graphismes appartiennent à l'éditeur. On les crée depuis le client du joueur, le paquet n'a donc rien à diffuser."),
("Disposition par personnage","Un guerrier et un mage ont besoin de touches et fenêtres différentes, chaque personnage garde les siennes."),
("Cabine d'essayage chez toi seulement","L'apparence change uniquement sur ton écran. Le vrai changement pour tous est fait par le serveur, donc impossible de tricher.")],
faq=[("Le jeu ne démarre pas ou bloque au choix du serveur","Remets le EWSF.EWS original et envoie le fichier RGMod.log du dossier du jeu."),
("Une fenêtre est vide","Il manque les données du serveur. Active le mode vitrine ou utilise les boutons de l'onglet Test."),
("Lettres bizarres dans certaines langues","Un client polonais peut manquer de certaines lettres françaises et turques. Le tchèque, l'allemand et l'anglais s'affichent bien."),
("La capture est noire","Joue en mode fenêtré plutôt qu'en plein écran."),
("Discord n'affiche pas le statut","Vérifie app_id dans RGMod.ini et que Discord tourne sur le même ordinateur.")],
lic="""<p>Le code est sous licence MIT. Il utilise NosTaleSDK (ApourtArtt), NosSDK, WidgetKit et ControllerSupport (bazizyon) ainsi que nlohmann/json, tous sous MIT. Leurs licences sont dans le dossier <code>third_party</code>.</p>
<p>NosTale est une marque et la propriété de son éditeur. Ce projet n'y est pas affilié et ne contient aucun fichier du jeu.</p>""",
foot="NosTale Client Studio · version 0.9.0 · documentation",
)

C["es"] = dict(
name="Español",
title="NosTale Client Studio",
lead="Una capa para el cliente NosTale 0.9.3 de servidores privados: ventanas nuevas, logros, eventos, probador, encuestas, panel de administración y 8 idiomas. Todo se configura en archivos de texto, sin programar.",
nav=["Inicio","Instalación","Atajos","Ventanas","Exhibición y capturas","Para dueños de servidor","Por qué así","Problemas","Licencias"],
kbd_title="Todos los atajos",
kbd_note="La misma tecla abre y cierra una ventana. Cada atajo se cambia en el archivo de la ventana, campo hotkey.",
k_rows=["Teclas F","Mayús + F","Teclado numérico","Acciones"],
actions=[("Alt+1 … 6","Habilidades de la ventana de teclas"),("Ctrl+1 … 8","Objetos de la barra de objetos"),("Ctrl+K","Modo cine (giro de cámara)"),("Ctrl+P","Captura con el logo del servidor"),("Ctrl+F12","Panel de administración"),("Alt+F1 … F7","Escenas para capturas")],
start="""<p>NosTale Client Studio es el archivo <code>EWSF.EWS</code> que el juego carga al iniciar. No cambia los archivos del juego. Añade sus propias ventanas, lee paquetes y habla con el servidor mediante paquetes propios <code>rg_…</code>.</p>
<ul><li><b>Para jugadores:</b> estadísticas, registro de botín, bestiario, probador, barra de objetos, teclas de habilidades, rueda de la fortuna, tutorial.</li>
<li><b>Para el servidor:</b> logros, tareas diarias, clasificación, encuestas, eventos con cuenta atrás, recompensas de conexión, gestor de mejoras, perfección SP, apuestas, panel de administración.</li>
<li><b>Para presentaciones:</b> modo exhibición con datos de ejemplo, escenas listas y capturas con logo.</li></ul>""",
install="""<ol><li>Haz una copia del <code>EWSF.EWS</code> original de la carpeta del juego, p. ej. como <code>EWSF_ORYGINAL.EWS</code>.</li>
<li>Copia en la carpeta del juego: <code>EWSF.EWS</code>, <code>RGMod.ini</code> y las carpetas <code>RGWindows</code>, <code>RGData</code> y <code>RGLang</code>.</li>
<li>Inicia el juego como siempre. Las ventanas se cargan solas y F10 abre los ajustes.</li>
<li>Para volver al juego limpio, restaura el <code>EWSF.EWS</code> original.</li></ol>
<p>Los nombres de objetos, monstruos, misiones y mapas no se incluyen porque pertenecen al editor del juego. El script <code>tools/data/make_rgdata.py</code> los crea a partir de tu propio cliente.</p>""",
windows="Ventanas y para qué sirven",
win_note="Las ventanas marcadas como «auto» aparecen solas cuando hay motivo: grupo, buff, evento, logro, cambio de mapa.",
auto="auto",
show="""<ol><li>F10 → pestaña <b>Exhibición</b> → <b>Exhibición: sí</b>. Todas las ventanas reciben datos de ejemplo de <code>RGData\\demo.json</code>.</li>
<li>Elige una escena (Alt+F1 … F7). Oculta las demás ventanas y coloca las suyas (<code>RGData\\scenes.json</code>).</li>
<li>Ctrl+P guarda una captura con el nombre del servidor y la fecha en la carpeta <code>Zrzuty</code>. Añade un logo como <code>RGData\\logo.png</code>.</li></ol>
<p>En modo exhibición no se guarda tu disposición de ventanas. Al desactivarlo, todo vuelve a su sitio.</p>""",
owner_files=[("RGWindows\\*.json","Un archivo por ventana. Un cambio guardado aparece en el juego en un segundo."),("RGData\\achievements.json","Logros y tareas diarias contados en el juego."),("RGData\\events.json","Calendario semanal de eventos."),("RGData\\login_rewards.json","Recompensas por días seguidos de conexión."),("RGData\\wheel.json","Casillas de la rueda de la fortuna."),("RGData\\upgrades.json","Probabilidades y costes para la calculadora."),("RGData\\descriptions.json","Descripciones propias de objetos al pasar el ratón."),("RGData\\themes.json","Temas de ventanas (p. ej. Navidad con nieve)."),("RGData\\tutorial.json","Pasos del tutorial."),("RGLang\\*.json","Traducciones y consejos."),("RGMod.ini","Idioma, tema, Discord, nombre del servidor en capturas.")],
owner_more="""<h3>Paquetes del servidor</h3><p>Todo lo que decide el servidor llega como paquetes <code>rg_…</code>: logros, clasificación, encuestas, eventos, rueda, mejoras. La lista completa con ejemplos está en <code>docs/SERVER-PACKETS.md</code> y un ejemplo de código C# para el emulador en <code>docs/SERVER-ACHIEVEMENTS.md</code>. Cada ventana tiene una pestaña <b>Test</b> que simula respuestas del servidor.</p>
<h3>Estado en Discord</h3><p>Crea una aplicación en el Discord Developer Portal, añade una imagen llamada <code>logo</code> y pon su ID en <code>RGMod.ini</code>, sección <code>[discord]</code>, campo <code>app_id</code>.</p>
<h3>Generador de ventanas</h3><p>El generador en el navegador muestra cada ventana y guarda un archivo JSON listo para la carpeta <code>RGWindows</code>.</p>""",
why=[("El servidor siempre decide","El cliente muestra ventanas y animaciones, pero recompensas, sorteos y mejoras los decide el servidor. Un mod manipulado no da ventaja."),
("Ventanas en archivos JSON","Una ventana nueva es un archivo de texto, no una nueva versión del programa. El dueño cambia el aspecto sin programador y sin reiniciar el juego."),
("Paquetes rg_…","El juego sin mod ignora paquetes desconocidos, así que el servidor puede enviarlos a todos. Quien no tiene el mod juega con normalidad."),
("Sin archivos del editor en el paquete","Nombres y gráficos pertenecen al editor. Los creamos desde el cliente del jugador, así que el paquete no distribuye nada de eso."),
("Disposición por personaje","Un guerrero y un mago necesitan teclas y ventanas distintas, así que cada personaje recuerda las suyas."),
("Probador solo para ti","El aspecto cambia solo en tu pantalla. El cambio real para todos lo hace el servidor, así que no se puede abusar.")],
faq=[("El juego no arranca o se queda en la selección de servidor","Restaura el EWSF.EWS original y envía el archivo RGMod.log de la carpeta del juego."),
("Una ventana está vacía","Faltan datos del servidor. Activa el modo exhibición o usa los botones de la pestaña Test."),
("Letras raras en algunos idiomas","Un cliente polaco puede no tener algunas letras francesas y turcas. Checo, alemán e inglés se ven bien."),
("La captura sale negra","Juega en modo ventana en lugar de pantalla completa."),
("Discord no muestra el estado","Revisa app_id en RGMod.ini y que Discord esté abierto en el mismo ordenador.")],
lic="""<p>El código tiene licencia MIT. Usa NosTaleSDK (ApourtArtt), NosSDK, WidgetKit y ControllerSupport (bazizyon) y nlohmann/json, todos con licencia MIT. Sus licencias están en la carpeta <code>third_party</code>.</p>
<p>NosTale es una marca y propiedad de su editor. Este proyecto no está vinculado a él y no contiene archivos del juego.</p>""",
foot="NosTale Client Studio · versión 0.9.0 · documentación",
)

C["it"] = dict(
name="Italiano",
title="NosTale Client Studio",
lead="Un'estensione per il client NosTale 0.9.3 dei server privati: nuove finestre, traguardi, eventi, camerino, sondaggi, pannello admin e 8 lingue. Si configura tutto in file di testo, senza programmare.",
nav=["Inizio","Installazione","Tasti","Finestre","Vetrina e screenshot","Per i gestori del server","Perché così","Problemi","Licenze"],
kbd_title="Tutte le scorciatoie",
kbd_note="Lo stesso tasto apre e chiude una finestra. Ogni scorciatoia si cambia nel file della finestra, campo hotkey.",
k_rows=["Tasti F","Maiusc + F","Tastierino numerico","Azioni"],
actions=[("Alt+1 … 6","Abilità dalla finestra dei tasti"),("Ctrl+1 … 8","Oggetti dalla barra oggetti"),("Ctrl+K","Modalità cinema (rotazione telecamera)"),("Ctrl+P","Screenshot con il logo del server"),("Ctrl+F12","Pannello admin"),("Alt+F1 … F7","Scene per screenshot")],
start="""<p>NosTale Client Studio è il file <code>EWSF.EWS</code> che il gioco carica all'avvio. Non modifica i file del gioco. Aggiunge finestre proprie, legge i pacchetti e parla con il server tramite pacchetti <code>rg_…</code>.</p>
<ul><li><b>Per i giocatori:</b> statistiche, registro bottino, bestiario, camerino, barra oggetti, tasti abilità, ruota della fortuna, tutorial.</li>
<li><b>Per il server:</b> traguardi, compiti giornalieri, classifica, sondaggi, eventi con conto alla rovescia, ricompense d'accesso, gestore potenziamenti, perfezione SP, scommesse, pannello admin.</li>
<li><b>Per le presentazioni:</b> modalità vetrina con dati d'esempio, scene pronte e screenshot con logo.</li></ul>""",
install="""<ol><li>Fai una copia dell'<code>EWSF.EWS</code> originale nella cartella del gioco, ad es. come <code>EWSF_ORYGINAL.EWS</code>.</li>
<li>Copia nella cartella del gioco: <code>EWSF.EWS</code>, <code>RGMod.ini</code> e le cartelle <code>RGWindows</code>, <code>RGData</code> e <code>RGLang</code>.</li>
<li>Avvia il gioco come sempre. Le finestre si caricano da sole, F10 apre le impostazioni.</li>
<li>Per tornare al gioco originale, ripristina l'<code>EWSF.EWS</code> originale.</li></ol>
<p>I nomi di oggetti, mostri, missioni e mappe non sono inclusi perché appartengono all'editore del gioco. Lo script <code>tools/data/make_rgdata.py</code> li crea dal tuo client.</p>""",
windows="Le finestre e a cosa servono",
win_note="Le finestre segnate «auto» compaiono da sole quando serve: gruppo, buff, evento, traguardo, cambio mappa.",
auto="auto",
show="""<ol><li>F10 → scheda <b>Vetrina</b> → <b>Vetrina: on</b>. Tutte le finestre ricevono dati d'esempio da <code>RGData\\demo.json</code>.</li>
<li>Scegli una scena (Alt+F1 … F7). Nasconde le altre finestre e dispone le proprie (<code>RGData\\scenes.json</code>).</li>
<li>Ctrl+P salva uno screenshot con nome del server e data nella cartella <code>Zrzuty</code>. Aggiungi un logo come <code>RGData\\logo.png</code>.</li></ol>
<p>In modalità vetrina la tua disposizione delle finestre non viene salvata. Disattivandola torna tutto com'era.</p>""",
owner_files=[("RGWindows\\*.json","Un file per finestra. Una modifica salvata compare nel gioco in un secondo."),("RGData\\achievements.json","Traguardi e compiti giornalieri contati nel gioco."),("RGData\\events.json","Calendario settimanale degli eventi."),("RGData\\login_rewards.json","Ricompense per giorni di accesso consecutivi."),("RGData\\wheel.json","Caselle della ruota della fortuna."),("RGData\\upgrades.json","Probabilità e costi per il calcolatore."),("RGData\\descriptions.json","Descrizioni oggetti al passaggio del mouse."),("RGData\\themes.json","Temi delle finestre (es. Natale con neve)."),("RGData\\tutorial.json","Passi del tutorial."),("RGLang\\*.json","Traduzioni e consigli."),("RGMod.ini","Lingua, tema, Discord, nome del server sugli screenshot.")],
owner_more="""<h3>Pacchetti del server</h3><p>Tutto ciò che decide il server arriva come pacchetti <code>rg_…</code>: traguardi, classifica, sondaggi, eventi, ruota, potenziamenti. L'elenco completo con esempi è in <code>docs/SERVER-PACKETS.md</code>, un esempio di codice C# per l'emulatore in <code>docs/SERVER-ACHIEVEMENTS.md</code>. Ogni finestra ha una scheda <b>Test</b> che simula le risposte del server.</p>
<h3>Stato su Discord</h3><p>Crea un'applicazione nel Discord Developer Portal, aggiungi un'immagine chiamata <code>logo</code> e inserisci il suo ID in <code>RGMod.ini</code>, sezione <code>[discord]</code>, campo <code>app_id</code>.</p>
<h3>Generatore di finestre</h3><p>Il generatore nel browser mostra l'anteprima di ogni finestra e salva un file JSON pronto per la cartella <code>RGWindows</code>.</p>""",
why=[("Decide sempre il server","Il client mostra finestre e animazioni, ma ricompense, estrazioni e potenziamenti li decide il server. Un mod manomesso non dà vantaggi."),
("Finestre in file JSON","Una nuova finestra è un file di testo, non una nuova versione del programma. Il gestore cambia l'aspetto senza programmatore e senza riavviare."),
("Pacchetti rg_…","Il gioco senza mod ignora i pacchetti sconosciuti, quindi il server può inviarli a tutti. Chi non ha il mod gioca normalmente."),
("Nessun file dell'editore nel pacchetto","Nomi e grafica appartengono all'editore. Li generiamo dal client del giocatore, quindi il pacchetto non distribuisce nulla di tutto ciò."),
("Disposizione per personaggio","Un guerriero e un mago hanno bisogno di tasti e finestre diversi, quindi ogni personaggio ricorda i propri."),
("Camerino solo per te","L'aspetto cambia solo sul tuo schermo. Il cambio vero per tutti lo fa il server, quindi non si può barare.")],
faq=[("Il gioco non parte o si blocca alla scelta del server","Ripristina l'EWSF.EWS originale e invia il file RGMod.log dalla cartella del gioco."),
("Una finestra è vuota","Mancano i dati del server. Attiva la modalità vetrina o usa i pulsanti della scheda Test."),
("Lettere strane in alcune lingue","Un client polacco può non avere alcune lettere francesi e turche. Ceco, tedesco e inglese si vedono bene."),
("Lo screenshot è nero","Gioca in finestra invece che a schermo intero."),
("Discord non mostra lo stato","Controlla app_id in RGMod.ini e che Discord sia aperto sullo stesso computer.")],
lic="""<p>Il codice è sotto licenza MIT. Usa NosTaleSDK (ApourtArtt), NosSDK, WidgetKit e ControllerSupport (bazizyon) e nlohmann/json, tutti sotto MIT. Le loro licenze sono nella cartella <code>third_party</code>.</p>
<p>NosTale è un marchio e proprietà del suo editore. Questo progetto non è collegato a esso e non contiene file del gioco.</p>""",
foot="NosTale Client Studio · versione 0.9.0 · documentazione",
)
