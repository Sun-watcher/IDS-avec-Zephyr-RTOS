## Installation de Zephyr

Allez sur ce le lien suivant pour installer Zephyr :
```sh
https://docs.zephyrproject.org/latest/develop/getting_started/index.html
```

Le projet est à mettre dans un dossier (/app par exemple) et /app doit se trouver dans le même répertoire courant que zephyr. Exemple : 

Projet/

├── app/

├── bootloader/

├── modules/

├── tools/

├── zephyr/

Pour la compilation : 
```sh
west build -b bbc_microbit_v2 -p
```
ou

```sh
west build -b adafruit_feather_nrf52840 -p
```

Les tests principaux sont :
    i2c_read_write_test.c pour les tests sur Bloom et SB
    tflm_i2c_read_write_test.cpp pour Tensorflow

Actuellement, Tensorflow ne fonctionne pas avec le microbit (problablement par manque de puissance, allocation d'un tensor impossible).

## Tensorflow
Zephyr OS n'ajoute pas automatiquement Tensorflow. Il faut lancer les commandes suivantes : 

```sh
west config manifest.project-filter -- +tflite-micro
west update
```


## Renode

Pour l'installation de Renode :

```sh
https://github.com/renode/renode
```

Pour lancer un script : 
```sh
s  @scripts/custom/main.resc
```
Mettez le chemin absolu du script si vous voulez utiliser celui qui est dans app/Renode/.
Il faut aussi changer la variable `$ORIGIN` dans le script. Mettez le chemin absolu de votre dossier app/.