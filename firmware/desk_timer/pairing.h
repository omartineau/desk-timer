#pragma once
#include <Arduino.h>

namespace dt {

// Appairage avec l'app Mac et réception chiffrée de l'agenda.
//
// 1. L'app envoie sa clé publique X25519 ; la carte répond avec la sienne. Chacun calcule le même
//    secret sans qu'il circule, et en tire une clé AES-256 et un code à 6 chiffres.
// 2. La carte affiche le code ; l'app aussi. La personne vérifie qu'ils sont identiques et touche
//    « Oui » sur la carte : c'est ce qui empêche un tiers de s'intercaler.
// 3. Ensuite, chaque agenda arrive chiffré et signé (AES-256-GCM) avec un horodatage : la carte
//    rejette ce qui ne vient pas du Mac appairé, ce qui a été modifié, ou ce qui est rejoué.
enum class PairState : uint8_t { None, Pending, Accepted, Rejected };

void pairingBegin();
bool paired();
String pairedName();
void unpair();

// Démarre un appairage. Renvoie false si un autre appairage attend déjà une réponse.
bool pairingStart(const uint8_t clientPub[32], const String &clientName, uint8_t devicePub[32]);
PairState pairingState(const uint8_t clientPub[32]);
void pairingAnswer(bool accept);  // appelé par l'écran
void pairingLoop();               // expiration après deux minutes sans réponse

// Déchiffre un message de l'app : base64 de nonce (12) + texte chiffré + étiquette (16).
enum class AgendaResult : uint8_t { Ok, Unauthorized, Stale, Malformed };
AgendaResult openAgenda(const String &base64, String &plain);

}  // namespace dt
