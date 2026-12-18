# Diagnostic réseau

[English](networktools.md) · [简体中文](networktools.zh-CN.md) · [日本語](networktools.ja.md) · [한국어](networktools.ko.md) · **Français**

PowerCommNetwork aide à distinguer un problème de connectivité IP, un port TCP indisponible et le choix d’une mauvaise interface.

1. Dans le lanceur, ouvrez **Diagnostic réseau**. Saisissez la cible, puis sélectionnez l’adresse source si le poste possède plusieurs interfaces.
2. Lancez un **Ping** ou un **test TCP**. Pour TCP, indiquez le port exact. Les préréglages ne font que renseigner le port : ils ne lancent pas le test.
3. Lisez les deux résultats séparément. Un Ping réussi ne prouve pas que le port TCP est ouvert. Une connexion TCP réussie ne vérifie ni le protocole applicatif ni la réponse de l’équipement.
4. En cas d’échec, consultez l’onglet des interfaces et des routes. La recherche IPv4 indique la route prévue, l’interface, le prochain saut et l’adresse source lorsqu’ils sont disponibles. Une connexion TCP réussie peut aussi fournir son adresse locale réelle. La route calculée n’atteste pas le chemin physique.
5. Dans l’onglet **ARP**, consultez le cache système pour la cible sur le même lien, ou pour la passerelle dans le cas contraire. L’absence d’entrée n’indique pas que l’équipement est hors ligne. La consultation ne modifie ni les interfaces ni les routes.

## Incidents intermittents

Le test TCP est ponctuel par défaut. Activez explicitement la répétition pour suivre une cible et un port fixes. Entre deux essais TCP, le programme attend cinq secondes après la fin du précédent. Les résultats et tendances de la session indiquent les échecs et le premier succès observé ensuite, pas la période exacte d’une coupure. Arrêtez l’essai avant d’exporter le dossier au format JSON. Le fichier contient le contexte et les échantillons conservés ; ce n’est pas une capture de paquets et il n’est pas envoyé automatiquement.

Pour les limites des tampons et les détails propres à chaque plateforme, consultez la [documentation technique (en anglais)](networktools.md).
