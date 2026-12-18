# Serveur de simulation IEC 61850

[English (référence détaillée)](iec61850server.md) · [Client MMS](iec61850client.fr.md)

En mode serveur, PowerComm61850 héberge sur la machine locale le service MMS d'IED simulés à partir de fichiers SCD, ICD ou CID. Selon la configuration, le démarrage ajoute des adresses IPv4 secondaires à l'interface hôte. Utilisez une interface autorisée sur un banc isolé, sans équipement de production raccordé. Ouvrir un modèle ne modifie pas le réseau et ne démarre aucun service.

## Préparer le modèle et l'interface d'essai

1. En mode serveur, chargez le [SCL d'exemple](examples/demostation.scd) ou le modèle du banc. Le dernier fichier ouvert avec succès peut être restauré, mais le serveur ne démarre pas automatiquement.
2. Vérifiez les IED, leurs points d'accès et les adresses de service déclarées dans la section `Communication`. Le serveur ne peut pas démarrer si le modèle ne fournit pas d'adresse ; il n'est pas possible de la remplacer par une adresse saisie manuellement.
3. Dans les paramètres réseau de démarrage, choisissez l'interface dédiée au banc et le réseau A ou B voulu. Les adresses de service doivent appartenir au sous-réseau calculé avec le masque de l'interface. Ajouter une adresse secondaire en `/32` ne rend pas un autre sous-réseau joignable sur ce lien.
4. Avant le démarrage, consultez le résultat des vérifications de sous-réseau et de détection de doublons locaux ou sur le lien. L'absence de réponse à la vérification ne prouve pas que l'adresse est libre. Limitez toute modification à l'interface d'essai autorisée.

La limite de connexions simultanées par IED et point d'accès se règle de 1 à 64 (5 par défaut) et ne change pas après démarrage. Le serveur utilise la copie du modèle chargée en mémoire : modifier le fichier d'origine ne recharge pas ce modèle.

## Modifier une valeur simulée et la vérifier côté client

1. Une fois le serveur démarré, vérifiez l'interface et les adresses de service dans la barre d'outils. Connectez un client MMS d'essai et lisez un point connu de l'IED simulé.
2. Sélectionnez un point dans la table pour voir son détail. Un double-clic sur un état ou une mesure modifiable ouvre l'éditeur de valeur simulée. Une ligne en lecture seule reste consultable, sans possibilité de modification.
3. Une valeur saisie serveur arrêté est une valeur préparée, pas une lecture en direct. Son application au démarrage est asynchrone : tout échec reste signalé et, en cas de succès, le serveur relit la valeur effective. Vérifiez-la également depuis le client.
4. Pour un essai de rapports, contrôlez séparément l'abonnement du client et la réception du rapport. Côté serveur, **État des rapports** (*Report Status*) affiche les sessions actives de l'IED sélectionné et l'état d'activation du bloc réellement observé. Sans événement d'observation, l'état reste inconnu.

**Événements de rapport** (*Report Events*) indique les opérations d'abonnement et de traitement d'envoi observées par le serveur. Confier un rapport à la pile d'envoi ne prouve pas sa réception ni son traitement par le client. Recoupez avec le journal côté client. Une trame brute qui ne permet pas d'identifier la session n'est pas attribuée par supposition.

## Arrêter le serveur et vérifier le nettoyage

- L'arrêt ou la fermeture retire les adresses secondaires ajoutées en fonction des paramètres de nettoyage. L'arrêt du service ne signifie pas à lui seul que les adresses ont été retirées : vérifiez la configuration et le résultat du nettoyage.
- Si la suppression échoue à la fermeture, vous pouvez relancer le nettoyage ou quitter en conservant les adresses. Dans ce dernier cas, les adresses restantes et les informations nécessaires à leur nettoyage ultérieur sont conservées. Contrôlez les adresses restantes selon la procédure de fin d'essai.
- Sous Linux, l'ajout d'adresses nécessite `ip` (iproute2) et `arping` (iputils) ; si l'outil nécessaire manque ou si la vérification échoue, l'ajout est bloqué. Sous Linux comme sous Windows, un contrôle limité au lien local n'exclut pas un conflit ailleurs.

Voir les [détails du serveur](iec61850server.md), le [journal de communication MMS](logging.md#iec-61850-field-diagnostics) et la [liste de vérification sur site](iec61850-field-checklist.md), en anglais. Une lecture ou un rapport reçu en boucle locale ne valide ni la configuration de l'interface physique, ni le réseau de terrain, ni la recette sur un IED réel.
