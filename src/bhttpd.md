# Spécifications Fonctionnelles : Serveur HTTP bhttpd

## 1. Options en Ligne de Commande (CLI)
*Règle de priorité : CLI > Fichier de configuration > Paramètres par défaut.*

### `-c <file>` (Fichier de configuration)
* **Comportement :** Spécifie un fichier de configuration personnalisé. Le fichier par défaut est ignoré.
* **Erreur :** Si `<file>` n'existe pas, quitter (code != 0) et afficher `bhttpd: <file>: No such file or directory` sur `stderr`.

### `-d` (Mode déboguage)
* **Comportement :** Active les logs de déboguage sur la sortie d'erreur standard (`stderr`).

### `-h` (Aide)
* **Comportement :** Affiche l'usage et la description des options sur `stderr`, puis quitte avec le code `0`.

### `-l <file>` (Fichier de logs)
* **Comportement :** Définit le chemin du fichier d'enregistrement des requêtes.

### `-p <port>` (Port d'écoute)
* **Comportement :** Définit le port TCP d'écoute.
* **Erreur :** Si invalid, afficher `Invalid argument` sur `stderr` et quitter (code != 0).

### `-r <dir>` (Répertoire racine)
* **Comportement :** Définit le répertoire contenant les fichiers à servir au client.

### `-s <file>` (Socket UNIX spécifique)
* **Comportement :** Active l'écoute sur un socket UNIX au chemin indiqué par `<file>`.

### `-S` (Socket UNIX par défaut)
* **Comportement :** Active l'écoute sur un socket UNIX au chemin par défaut (`/opt/bhttpd/run/bhttpd.sock`).

### `-w <str>` (Mode de concurrence)
* **Comportement :** Sélectionne la gestion des requêtes multiples. Valeurs strictes acceptées : `poll`, `fork`, `thread`.
* **Erreur :** Si valeur différente, afficher `bhttpd: Invalid working mode <str>` sur `stderr` et quitter (code != 0).

### Option non reconnue
* **Erreur :** Afficher `Invalid option` + le message d'aide (`-h`) sur `stderr`, puis quitter (code != 0).

---

## 2. Fichier de Configuration
* **Clés supportées :** `debug` (`on`/`off`), `port` (1-65535), `rootdir`, `logfile`, `unixsock`.
* **Règles de parsing :**
  * Ignorer les escapes autour du signe `=`.
  * Remplacer manuellement le symbol `~` par le répertoire personnel de l'utilisateur (via `getpwuid`).
* **Gestion du socket UNIX (`unixsock`) :** Si le fichier spécifié existe déjà, il doit être supprimé avec `unlink(2)` avant d'y attacher le serveur.

---

## 3. Réseau et Sockets

### Sockets Serveur
* **IPv4 (TCP) :** Configurer un socket `AF_INET` avec `bind` et `listen`.
* **UNIX :** Configurer un socket local `AF_UNIX` (struct `sockaddr_un`).
* **Options obligatoires :** Appliquer `SO_REUSEADDR` au socket Inet via `setsockopt` (évite le blocage du port au redémarrage).
* **Boucle principale :** Le serveur doit tourner indéfiniment (boucle infinie sur `accept`).

---

## 4. Protocole HTTP et Traitement des Requêtes

### Validation de la requête (HTTP/1.0)
* **Format attendu :** `Method SP Request-URI SP HTTP-Version CRLF` (URL absolue uniquement).
* **Méthodes autorisées :** `GET`, `HEAD`, `POST`.
* **Implémentation :** Utiliser une expression régulière via `regcomp`/`regexec`.
  * *Regex suggérée :* `"(GET|HEAD|POST) (/[\\]*) HTTP/1.0"`

### Réponses du Serveur
* **Requête valide (Match regex) :**
  * Envoyer `HTTP/1.0 200 OK` (Status-Line).
  * Inclure des entêtes (ex: `Content-Length`).
  * Inclure le corps de la réponse (ex: fichier HTML).
* **Requête invalide (No Match) :**
  * Envoyer `HTTP/1.0 400 Bad Request`.
  * Inclure un corps HTML formaté avec un message d'erreur.

---

## 5. Modes de Concurrence (`-w`)

### Mode `poll`
* Sockets (Inet et UNIX) configurés en mode **non bloquant** (`fcntl`).
* Utilisation d'un tableau `struct pollfd` pour écouter simultanément les sockets serveurs et les sockets clients connectés.

### Mode `fork`
* Duplication du processus pour chaque nouveau client.
* **Impératif :** Le processus parent doit ignorer les signaux `SIGCHLD` pour éviter la création de processus zombies.

### Mode `thread`
* Création d'un thread par client (`pthread_create`).
* **Impératif :** Rendre atomique toute modification de variable partagée (utilisation de mutex).

---

## 6. Journalisation et Déboguage

### Fichier de Logs (`-l` / `logfile`)
* **Déclencheur :** Écriture d'une ligne à chaque requête traitée.
* **Comportement :** Créer le fichier s'il n'existe pas. Ajouter à la fin s'il existe (append).
* **Format strict :** `<date> <time> "<request>" <code> <size>`
  * *Exemple :* `2026-10-10 01:42:00 "GET /index.html HTTP/1.0" 200 1257`

### Sortie de Déboguage (`-d` / `debug`)
* **Format de sortie :** Sur `stderr` uniquement.
* **Préfixe obligatoire :** Doit contenir la chaîne `dbg` (ex: `[dbg]`).
* **Traçabilité :** Doit inclure le nom du fichier source et la ligne ayant généré l'affichage (ex: `(src/bhttpd.c:420)`).
* **Contenu attendu :** Valeurs des options de sockets, états de configuration, indices de descripteurs de fichiers, etc.

---

## 7. Compilation et Déploiement
* **Compilateur :** GCC.
* **Flags stricts :** `-Wall -Werror`.
* **Makefile :** Doit inclure une règle `install` pour placer l'exécutable dans `/opt/bhttpd/sbin/` et gérer l'arborescence requise (`var/log/`, `etc/`, `srv/`).
