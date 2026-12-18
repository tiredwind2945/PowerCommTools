# Guide de PowerCommModbus

[English](modbusguide.md) · [简体中文](modbusguide.zh-CN.md) · [日本語](modbusguide.ja.md) · [한국어](modbusguide.ko.md) · **Français** <!-- web-only -->

PowerCommModbus propose un **maître TCP**, un **maître RTU** et un **simulateur TCP**. Le maître émet des requêtes réelles ; il ne capture pas passivement le trafic. Commencez par une lecture seule sur le simulateur local, sans équipement de terrain. Le bouton de documentation dans la barre de titre ouvre ce guide. Les libellés en anglais entre parenthèses renvoient à l’interface des captures.

## Prise en main

### Lire 230,5 V sans raccorder d’appareil

1. Ouvrez **PowerCommModbus** depuis le lanceur et choisissez **TCP Simulator → Open Simulator**. Vérifiez que l’écoute est limitée à **127.0.0.1**. Un modèle neuf utilise le port `1502` et l’identifiant d’unité `1`. Corrigez les réglages précédemment enregistrés si nécessaire avant le démarrage.
2. Vérifiez la tension de phase dans la table du compteur. Si le modèle a été modifié, réinitialisez-le (**Reset Template**) à l’arrêt. Laissez désactivées la variation chaque seconde et l’autorisation d’écriture par le maître. Démarrez et vérifiez l’état « à l’écoute ».
3. Cliquez sur **Test Read**. Le logiciel ouvre le maître TCP et préremplit l’adresse locale, le port, l’identifiant d’unité et la requête : fonction `03`, **offset protocolaire `0`**, **quantité `2`**, `Float32 ABCD`, facteur `1`. **Aucune connexion ni requête n’est encore lancée.**
4. Cliquez sur **Connect**, puis sur **Send Request**. Dans le tableau de réponse, deux registres bruts doivent donner une valeur décodée de `230.5` (**230,5 V**). La lecture de test ne prend pas la main sur une connexion existante ; déconnectez-la uniquement si vous pouvez le faire, ou terminez l’essai précédent.
5. Dans le simulateur, éditez la tension de phase (**Edit value**), saisissez `250.25` et appliquez. Renvoyez la requête dans le maître TCP : le résultat attendu est **250,25 V**. Terminez la lecture temporaire (**End Test Read**) pour restaurer le formulaire précédent, puis arrêtez l’écoute.

Changer d’onglet ne déconnecte pas activement le maître et n’arrête pas le simulateur. « Connecté » et « À l’écoute » sont deux états distincts : aucun ne prouve que l’interrogation cyclique est active. Quitter un onglet maître arrête son cycle automatique, qui ne reprend pas au retour sans intervention de l’utilisateur.

## Maître TCP

[Lecture de test du compteur, interface anglaise](../images/modbus/en/tcp.png)

1. Terminez toute lecture temporaire. Saisissez l’adresse IP, le port et l’identifiant d’unité de l’équipement d’essai autorisé. La connexion valide ces champs ensemble ; l’enregistrement de la configuration ne transmet rien.
2. Ouvrez ou créez une requête. La fonction `03` lit les registres de maintien (*holding registers*) et la fonction `04` les registres d’entrée. Déterminez l’adresse de début et la quantité à partir de la table de l’appareil.
3. Choisissez le format correspondant à la documentation de l’équipement. Un numéro de registre préfixé ne doit pas être saisi comme un offset.

| Adresse documentée | Format choisi | Valeur à saisir | Offset transmis |
| --- | --- | --- | --- |
| Registre de maintien `40001` (fonction `03`) | Numéro du manuel | `40001` | `0` |
| Registre d’entrée `30002` (fonction `04`) | Numéro du manuel | `30002` | `1` |
| Offset protocolaire `20` | Offset protocolaire | `20` | `20` |

4. Choisissez le type, l’ordre des octets/mots et le facteur puis envoyez. L’envoi utilise le formulaire affiché, sans exiger l’enregistrement préalable du modèle.

### Décoder les registres

- Les types `UInt16` et `Int16` occupent **un registre** ; `UInt32`, `Int32` et `Float32`, **deux registres consécutifs**. La quantité compte les registres, pas les valeurs physiques. Un couple de 32 bits incomplet reste vide.
- Pour les octets reçus `A B C D`, `ABCD` ne change rien, `CDAB` échange les mots, `BADC` inverse les octets dans chaque mot et `DCBA` combine les deux opérations. Appuyez-vous sur le manuel et un résultat connu ; une valeur plausible ne suffit pas. Le facteur s’applique à la valeur décodée, pas aux octets bruts.
- Dans les détails de transaction et l’interrogation cyclique, vérifiez l’offset, la transaction et les octets TX/RX. Un aperçu n’est pas un envoi. En session normale, seules les lectures `03`/`04` vérifiées peuvent être répétées ; le cycle s’arrête en quittant l’onglet. La lecture de test ne permet ni écriture ni interrogation cyclique.
- Les écritures ponctuelles `06`/`0x10` sont exclues de cet essai. Avant une écriture manuelle autorisée, confirmez la cible effective, l’identifiant d’unité, l’offset et la valeur. Aucune écriture ne peut être ajoutée au cycle.

## Maître RTU

[Maître RTU à l’arrêt, interface partiellement localisée](../images/modbus/en/rtu.png)

1. Dans la barre d’outils, choisissez le port série, le débit et le format de trame. Actualisez si le port manque. Si le port précédent a disparu, l’actualisation peut sélectionner le premier port disponible : revérifiez avant d’ouvrir. Un port ouvert indique seulement que l’ouverture locale a réussi, pas qu’un esclave a répondu.
2. N’activez le pilotage de direction RS-485 par RTS que si la documentation de l’adaptateur l’exige en semi-duplex. Laissez-le désactivé en duplex intégral ou avec commutation automatique.
3. Choisissez une adresse d’esclave de `1` à `247`, une fonction `03` ou `04`, le format d’adresse, le début et la quantité. La conversion numéro/offset est identique à celle de TCP. L’adresse d’esclave est celle de l’appareil, pas du port série.
4. Choisissez type, ordre et facteur, puis envoyez. Utilisez `AB` ou `BA` sur 16 bits, ou l’ordre documenté sur 32 bits, par exemple `ABCD`. Comparez valeurs brutes, résultats décodés et adresses effectives. En fenêtre étroite, ouvrez le panneau combiné des détails et du cycle. Les libellés et facteurs d’une requête intégrée ne s’appliquent pas forcément à un appareil ou à une plage modifiée.
5. Enregistrer le modèle ne l’envoie pas. Pour automatiser une lecture, ajoutez explicitement une requête `03`/`04`, activez le cycle et réglez l’intervalle. Le cycle est désactivé par défaut et s’arrête à la sortie de l’onglet. Les écritures `06`/`10` nécessitent une confirmation manuelle et ne sont jamais répétées automatiquement.

Le simulateur TCP local ne répond pas en RTU. Il faut un appareil autorisé ou un esclave série sur banc isolé. Sans réponse réelle, aucun exemple ne remplit la table de résultats.

## Simulateur TCP

[Simulateur de compteur local, interface anglaise](../images/modbus/en/simulator.png)

Un seul compteur est simulé, avec une table fixe et une écoute limitée à `127.0.0.1`, inactive jusqu’au démarrage. L’enregistrement du modèle conserve les valeurs, le port et l’unité, mais n’active ni écoute, ni écriture, ni variation périodique au prochain démarrage. La réinitialisation à l’arrêt rétablit les valeurs intégrées. Arrêter l’écoute arrête aussi la variation.

| Zone | Offset protocolaire | Contenu |
| --- | --- | --- |
| Registres de maintien | `0–1` / `2–3` / `4` | Tension de phase et fréquence (`Float32 ABCD`), puissance (`UInt16`) |
| Registres d’entrée | `0–1` | Énergie cumulée et température ambiante (`UInt16` chacune) |
| Bobines / entrées discrètes | `0–1` dans chaque zone | Relais simulés / indicateurs d’alarme et de marche |

Pour vérifier une lecture, appliquez une nouvelle valeur simulée et répétez la requête depuis le maître. La tension peut varier chaque seconde ; la modifier à la main arrête la variation. Le simulateur accepte les lectures `01/02/03/04` et refuse les écritures par défaut. L’autorisation explicite avant démarrage permet uniquement l’écriture des bobines et registres de maintien simulés et configurés. Aucune modification de matériel n’en résulte. Les lectures `03`/`04` suffisent pour le parcours de ce guide.

Pas d’écoute sur une interface externe, de mode esclave RTU, d’import de table de points, d’unités multiples ni d’injection de défauts. Un essai en boucle locale ne constitue pas une réception sous Windows avec du matériel série physique, ni sur un automate ou une installation réels.

## Dépannage

Vérifiez d’abord le mode, la cible prévue et la requête. Ouvrez les trames du journal et comparez les TX/RX effectifs, l’offset et la quantité. Un simple aperçu ne prouve pas la transmission.

| Symptôme | Vérification |
| --- | --- |
| Impossible de démarrer le simulateur ou délai de connexion TCP dépassé | Distinguez l’échec d’écoute de l’échec de connexion. Choisissez un port local libre au besoin et vérifiez la cible du maître. La lecture de test renseigne automatiquement ce port. Aucune autre machine n’accède au simulateur en boucle locale. L’identifiant d’unité intervient après la connexion TCP, dans la requête Modbus. |
| La lecture de test ne change pas de page | Lisez l’avis du simulateur. Le test ne change pas la cible d’une session active. Ne déconnectez que si la session peut être arrêtée sans risque ; pour un essai en cours, terminez d’abord la lecture de test. Connectez-vous puis envoyez manuellement. |
| TCP connecté ou port série ouvert, sans réponse | Vérifiez l’envoi réel, pas seulement l’enregistrement ou l’aperçu. En RTU, contrôlez port, débit, format, adresse et direction. Un délai dépassé ne suffit pas à identifier un défaut de câble, d’appareil ou de configuration. |
| Le simulateur renvoie `0x02` ou `0x0B` | Pour ce modèle fixe, vérifiez le format d’adresse, la zone et la quantité pour `0x02`, et la concordance de l’identifiant d’unité pour `0x0B`. Pour tout autre appareil, consultez son code d’exception et sa documentation. |
| CRC erroné, ou absence de réponse RTU | Un CRC erroné indique un rejet de validation ; une expiration signifie qu’aucune réponse valide et correspondante n’est arrivée. Inspectez TX/RX bruts ; un résultat précédent ne prouve rien sur cette requête. |
| Valeurs décodées incorrectes, vides ou dans une unité inattendue | Contrôlez dans la table de points la fonction, l’offset, le type, le nombre de registres consécutifs, l’ordre et le facteur. Rejouez d’abord l’exemple de tension si nécessaire. |
| Plus d’actualisation automatique au retour dans l’onglet maître | Repérez l’avis d’arrêt du cycle et vérifiez que la connexion reste ouverte. Réactivez le cycle au besoin, ou faites une lecture manuelle. |
