# xAI studio — portage web embarqué (branche de travail)

Source UI : gptconnector/projects/2026-11-30-xbox-ai-chat (V30). HTML/CSS et éditeur visuel conservés. Le navigateur envoie des commandes same-origin à /studio et consulte l'état du worker ; les requêtes d'inférence, imports, graphes, répétitions et sauvegardes sont exécutés dans le processus Xbox. Aucun PHP, IndexedDB ou localStorage.

- GET / : interface embarquée, /health : ancien diagnostic JSON.
- POST /studio avec X-Studio-Request: 1 : status, start, stop, load, save, sessions, clearImages, prefs, prefsSave.
- LocalState studio-workflows.json (24 MiB), studio-sessions.json (64 MiB), studio-preferences.json (8 KiB) ; remplacement via StorageFile.
- Une seule tâche studio à la fois ; calcul via les handlers xllama existants et la même admission.
- Workflow : plan topologique côté Xbox, actions joignables depuis le déclencheur, répétitions et checkpoints. Les sorties et images sont relues à la reconnexion.
- Import : catalogue embarqué et fichiers épinglés, téléchargement et chargement côté serveur. Les routes /v1 et /api restent disponibles hors tâche studio.
- Les tâches continuent après fermeture du navigateur, tant que l'application Xbox reste active. En cas d'arrêt de la console, les workflows interrompus sont marqués arrêtés à la reprise.
- Pas de contrôle d'accès utilisateur : réseau local de confiance uniquement ; le marqueur same-origin évite les appels ordinaires depuis un autre site, sans constituer une authentification.
- Le stockage est commun à tous les navigateurs de la Xbox, pas de migration automatique des données du site distant.
- Annulation texte via le drapeau du moteur ; image via le drapeau diffusion ; pas d'annulation d'un import en cours, comme dans V30.

**Statut :** intégration de travail, syntaxe JavaScript vérifiée ; compilation UWP et test sur Xbox non effectués. Ne pas fusionner main avant revue et validation.
