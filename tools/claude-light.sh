#!/bin/sh
# Affiche l'état de Claude Code sur la lampe.
#   claude-light.sh work   → roue de couleur (Claude travaille)
#   claude-light.sh wait   → bleu (à toi de jouer : réponse ou permission)
#   claude-light.sh normal → blanc chaud, luminosité du potar (jamais « éteint »)
#
# Hors de la maison, rien n'est envoyé : on compare la MAC du routeur
# (passerelle par défaut) à celle de la box. Coût : ~3 ms, aucune requête réseau.
# Le curl part en arrière-plan : le hook ne bloque jamais Claude.

LAMP="${CLAUDE_LIGHT_HOST:-smart-light.local}"
HOME_GW_MAC="${CLAUDE_LIGHT_GW_MAC:-8c:97:ea:31:95:39}"

gw=$(route -n get default 2>/dev/null | awk '/gateway:/{print $2}')
[ -n "$gw" ] || exit 0
arp -n "$gw" 2>/dev/null | grep -qi "$HOME_GW_MAC" || exit 0

case "$1" in
  work) path="light/Lampe/turn_on?effect=Roue&brightness=180" ;;
  wait) path="light/Lampe/turn_on?effect=None&r=0&g=0&b=255&brightness=180" ;;
  normal) path="button/Normal/press" ;;
  *)    echo "usage: $0 work|wait|normal" >&2; exit 2 ;;
esac

if [ -n "$CLAUDE_LIGHT_DRY_RUN" ]; then
  echo "POST http://$LAMP/$path"
  exit 0
fi

# -4 : en IPv6, la résolution .local bloque jusqu'au timeout sur macOS.
# -d '' : le web_server ESPHome exige un Content-Length (sinon HTTP 411).
curl -4 -s -o /dev/null --max-time 2 -d '' "http://$LAMP/$path" >/dev/null 2>&1 &
exit 0
