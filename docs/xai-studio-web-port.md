# xAI studio – portage web embarqué (branche de travail)

Source UI : gptconnector/projects/2026-11-30-xbox-ai-chat (V30).
Ce commit apporte le serveur de fichiers, l'état LocalState, l'admission d'un worker et le moteur de tâches indépendant du socket. Les routes /v1 et /api existantes restent disponibles. /health reste le point de diagnostic ; / affiche le studio.

**Branche non livrable à ce stade :** les sources UI sont copiées pour référence, mais leur raccordement aux commandes /studio et à la persistance Xbox est à terminer. Pas de fusion main avant adaptation et validation.

Les fichiers studio-workflows.json et studio-sessions.json sont partagés sur la console. L'API du studio exige un POST same-origin avec X-Studio-Request: 1 ; ce n'est pas une authentification. Réseau local de confiance uniquement. L'exécution persiste après fermeture du navigateur, mais pas après arrêt/suspension de l'application Xbox. Un workflow interrompu est marqué arrêté au prochain démarrage.
