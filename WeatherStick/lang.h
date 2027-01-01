// WeatherStick - all texts in five languages. T(ID) gives the text in the language chosen on the setup page.
#pragma once
#include <stdint.h>
enum Lang : uint8_t { L_EN, L_NL, L_DE, L_FR, L_ZH, L_COUNT };
extern uint8_t lang;
extern const char* const LANG_NAME[L_COUNT];
extern const char* const LANG_CODE[L_COUNT];      // html, place search
extern const char* const LANG_VOICE[L_COUNT];     // Google text-to-speech

#define TEXTS \
/* weather */ \
X(W0,  "Clear","Onbewolkt","Klar","Ciel clair","晴") \
X(W1,  "Mostly clear","Overwegend helder","Meist klar","Plutôt dégagé","大致晴朗") \
X(W2,  "Partly cloudy","Half bewolkt","Teils bewölkt","Éclaircies","多云") \
X(W3,  "Cloudy","Bewolkt","Bewölkt","Couvert","阴天") \
X(W45, "Fog","Mist","Nebel","Brouillard","有雾") \
X(W48, "Rime fog","Rijpmist","Reifnebel","Brouillard givrant","冻雾") \
X(W51, "Light drizzle","Lichte motregen","Leichter Niesel","Bruine légère","轻微毛毛雨") \
X(W53, "Drizzle","Motregen","Nieselregen","Bruine","毛毛雨") \
X(W55, "Heavy drizzle","Zware motregen","Starker Niesel","Forte bruine","浓密毛毛雨") \
X(W56, "Freezing drizzle","IJzelende motregen","Gefrierender Niesel","Bruine verglaçante","冻毛毛雨") \
X(W61, "Light rain","Lichte regen","Leichter Regen","Pluie faible","小雨") \
X(W63, "Rain","Regen","Regen","Pluie","中雨") \
X(W65, "Heavy rain","Zware regen","Starker Regen","Forte pluie","大雨") \
X(W66, "Freezing rain","IJzel","Gefrierender Regen","Pluie verglaçante","冻雨") \
X(W71, "Light snow","Lichte sneeuw","Leichter Schnee","Neige faible","小雪") \
X(W73, "Snow","Sneeuw","Schnee","Neige","中雪") \
X(W75, "Heavy snow","Zware sneeuw","Starker Schnee","Forte neige","大雪") \
X(W77, "Snow grains","Korrelsneeuw","Schneegriesel","Neige en grains","米雪") \
X(W80, "Light showers","Lichte buien","Leichte Schauer","Averses faibles","小阵雨") \
X(W81, "Rain showers","Regenbuien","Regenschauer","Averses","阵雨") \
X(W82, "Heavy showers","Zware buien","Starke Schauer","Fortes averses","强阵雨") \
X(W85, "Snow showers","Sneeuwbuien","Schneeschauer","Averses de neige","阵雪") \
X(W86, "Heavy snow showers","Zware sneeuwbuien","Starke Schneeschauer","Fortes averses de neige","强阵雪") \
X(W95, "Thunderstorm","Onweer","Gewitter","Orage","雷暴") \
X(W96, "Thunderstorm with hail","Onweer met hagel","Gewitter mit Hagel","Orage avec grêle","雷暴伴冰雹") \
X(W99, "Severe thunderstorm, hail","Zwaar onweer, hagel","Starkes Gewitter, Hagel","Orage violent, grêle","强雷暴伴冰雹") \
X(WUNK,"Unknown","Onbekend","Unbekannt","Inconnu","未知") \
/* days, wind directions */ \
X(D0, "Sun","Zo","So","Dim","周日") \
X(D1, "Mon","Ma","Mo","Lun","周一") \
X(D2, "Tue","Di","Di","Mar","周二") \
X(D3, "Wed","Wo","Mi","Mer","周三") \
X(D4, "Thu","Do","Do","Jeu","周四") \
X(D5, "Fri","Vr","Fr","Ven","周五") \
X(D6, "Sat","Za","Sa","Sam","周六") \
X(K0, "N","N","N","N","北") \
X(K1, "NE","NO","NO","NE","东北") \
X(K2, "E","O","O","E","东") \
X(K3, "SE","ZO","SO","SE","东南") \
X(K4, "S","Z","S","S","南") \
X(K5, "SW","ZW","SW","SO","西南") \
X(K6, "W","W","W","O","西") \
X(K7, "NW","NW","NW","NO","西北") \
X(BFT,"Bft","Bft","Bft","Bft","级") \
/* now */ \
X(FEELS,"Feels like ","Voelt als ","Gefühlt ","Ressenti ","体感 ") \
X(MAXT, "Max ","Max ","Max ","Max ","最高 ") \
X(MINT, "Min ","Min ","Min ","Min ","最低 ") \
/* details */ \
X(DETAILS,"Details","Details","Details","Détails","详情") \
X(WIND,   "WIND km/h","WIND km/u","WIND km/h","VENT km/h","风速 km/h") \
X(HUMID,  "HUMIDITY","VOCHT","FEUCHTE","HUMIDITÉ","湿度") \
X(H_DRY,  "dry","droog","trocken","sec","干燥") \
X(H_OK,   "pleasant","prettig","angenehm","agréable","舒适") \
X(H_WET,  "humid","vochtig","feucht","humide","潮湿") \
X(BARO,   "BARO hPa","DRUK hPa","DRUCK hPa","PRESS. hPa","气压 hPa") \
X(P_UP,   "rising","stijgend","steigend","en hausse","上升") \
X(P_DOWN, "falling","dalend","fallend","en baisse","下降") \
X(P_SAME, "steady","stabiel","stabil","stable","稳定") \
X(UVMAX,  "UV MAX","UV MAX","UV MAX","UV MAX","紫外线") \
X(UV0,    "low","laag","niedrig","faible","低") \
X(UV1,    "moderate","matig","mäßig","modéré","中等") \
X(UV2,    "high","hoog","hoch","élevé","高") \
X(UV3,    "very high","zeer hoog","sehr hoch","très élevé","很高") \
X(UV4,    "extreme","extreem","extrem","extrême","极高") \
X(RAINTDY,"RAIN TODAY","REGEN","REGEN","PLUIE","今日降水") \
X(SUN,    "SUN","ZON","SONNE","SOLEIL","日出日落") \
/* rain */ \
X(RAINFC, "Rain forecast","Regenverwachting","Regenvorschau","Prévision pluie","降雨预报") \
X(NORAIN_D,"No rain data","Geen regendata","Keine Regendaten","Pas de données","无降雨数据") \
X(R_DRYAT,"Rain, dry at %02d:%02d","Regen, droog om %02d:%02d","Regen bis %02d:%02d","Pluie jusqu'à %02d:%02d","下雨，%02d:%02d停") \
X(R_2H,   "Rain next 2 hours","2 uur lang regen","2 Stunden Regen","Pluie pendant 2 h","未来2小时有雨") \
X(R_IN,   "Rain in %d min","Regen over %d min","Regen in %d Min.","Pluie dans %d min","%d分钟后下雨") \
X(R_NONE, "Dry next 2 hours","2 uur droog","2 Stunden trocken","Sec pendant 2 h","未来2小时无雨") \
X(NOWLC,  "now","nu","jetzt","maint.","现在") \
/* warnings */ \
X(WARN,   "Warnings","Waarschuwingen","Warnungen","Alertes","预警") \
X(WARN_NO,"Nothing notable expected","Geen bijzonderheden","Nichts Besonderes","Rien à signaler","没有预警") \
X(WARN_OWN,"own estimate, not an official warning","eigen schatting, niet officieel","eigene Schätzung, nicht amtlich","estimation, pas une alerte officielle","自行估算，非官方预警") \
X(WN_GUST,"Wind gusts up to %ld km/h","Windstoten tot %ld km/u","Windböen bis %ld km/h","Rafales jusqu'à %ld km/h","阵风可达%ld公里/小时") \
X(WN_HAIL,"Thunderstorm with hail","Onweer met hagel","Gewitter mit Hagel","Orage avec grêle","雷暴伴冰雹") \
X(WN_THUN,"Thunderstorm possible","Onweer mogelijk","Gewitter möglich","Orage possible","可能有雷暴") \
X(WN_HEAT,"Heat up to %ld degrees","Hitte tot %ld graden","Hitze bis %ld Grad","Chaleur : %ld degrés","高温可达%ld度") \
X(WN_COLD,"Frost down to %ld degrees","Vorst tot %ld graden","Frost bis %ld Grad","Gel jusqu'à %ld degrés","低温可达%ld度") \
X(WN_RAIN,"Heavy rain: %ld mm","Veel regen: %ld mm","Viel Regen: %ld mm","Forte pluie : %ld mm","大雨：%ld毫米") \
X(WN_ICE, "Freezing rain / icy roads","IJzel of gladheid","Glatteis möglich","Risque de verglas","冻雨或路面结冰") \
X(WN_SNOW,"Heavy snowfall","Zware sneeuwval","Starker Schneefall","Fortes chutes de neige","强降雪") \
/* hours, days */ \
X(H24,    "Next 24 hours","Komende 24 uur","Nächste 24 Std.","Prochaines 24 h","未来24小时") \
X(WEEK1,  "This week","Deze week","Diese Woche","Cette semaine","本周") \
X(WEEK2,  "Days 8 - 14","Dag 8 - 14","Tag 8 - 14","Jours 8 à 14","第8-14天") \
X(NODATA, "No data","Geen gegevens","Keine Daten","Pas de données","没有数据") \
X(TODAY,  "Now","Nu","Jetzt","Auj.","今天") \
/* burn advice */ \
X(BURN,   "Burn advice","Stookwijzer","Kaminofen","Feu de bois","烧柴建议") \
X(B_NONE, "No advice","Geen advies","Keine Angabe","Pas d'avis","暂无建议") \
X(B_NO,   "Don't burn","Niet stoken","Nicht heizen","Pas de feu","请勿烧柴") \
X(B_RATHER,"Better not","Liever niet","Lieber nicht","À éviter","最好不要") \
X(B_OK,   "OK to burn","Stoken mag","Heizen ist ok","Feu possible","可以烧柴") \
X(B1A, "Bft %d: light wind,","Bft %d: weinig wind,","Bft %d: wenig Wind,","Bft %d : peu de vent,","%d级：风力小，") \
X(B1B, "smoke clears poorly","rook trekt slecht weg","Rauch zieht schlecht ab","la fumée stagne","烟雾不易散去") \
X(B2A, "Air quality poor (AQI %d)","Lucht slecht (AQI %d)","Luft schlecht (AQI %d)","Air mauvais (AQI %d)","空气质量差 (AQI %d)") \
X(B2B, "smoke makes it worse","rook maakt het erger","Rauch verschlimmert es","la fumée l'aggrave","烟雾会使其恶化") \
X(B3A, "Air quality fair (AQI %d)","Lucht matig (AQI %d)","Luft mäßig (AQI %d)","Air moyen (AQI %d)","空气质量一般 (AQI %d)") \
X(B3B, "better not to burn","stook liever niet","lieber nicht heizen","évitez le feu","最好不要烧柴") \
X(B4A, "Fog: smoke lingers","Mist: rook blijft","Nebel: Rauch bleibt","Brouillard : la fumée","有雾：烟雾滞留") \
X(B4B, "close to the ground","in de buurt hangen","in Bodennähe","reste près du sol","在地面附近") \
X(B5A, "High pressure, light wind","Hoge druk, weinig wind:","Hochdruck, wenig Wind:","Haute pression, calme :","高气压，风力小：") \
X(B6A, "Air quality unknown,","Lucht onbekend,","Luftwerte unbekannt,","Qualité de l'air ?","空气质量未知，") \
X(B6B, "light wind","weinig wind","wenig Wind","peu de vent","风力小") \
X(B0A, "Bft %d: smoke blows away","Bft %d: rook waait weg","Bft %d: Rauch zieht ab","Bft %d : fumée dispersée","%d级：烟雾会散去") \
X(B0B, "air good, burn dry wood","lucht goed, droog hout","Luft gut, trockenes Holz","air bon, bois sec","空气良好，用干柴") \
X(B0C, "burn dry wood sparingly","droog hout, zuinig","trockenes Holz, sparsam","bois sec, petit feu","少量使用干柴") \
X(NOWUC, "NOW","NU","JETZT","MAINT.","现在") \
X(PD0, "morning","ochtend","Morgen","matin","早上") \
X(PD1, "afternoon","middag","Mittag","après-midi","下午") \
X(PD2, "evening","avond","Abend","soir","晚上") \
X(PD3, "night","nacht","Nacht","nuit","夜间") \
X(PS0, "morn","ocht","Morg","mat","早") \
X(PS1, "aft","mid","Mitt","a-m","午") \
X(PS2, "eve","avond","Abd","soir","晚") \
X(PS3, "night","nacht","Nacht","nuit","夜") \
/* status and setup */ \
X(ST_START, "Starting...","Starten...","Start...","Démarrage...","正在启动...") \
X(ST_WIFI,  "Connecting to Wi-Fi...","Verbinden met wifi...","WLAN wird verbunden...","Connexion au Wi-Fi...","正在连接Wi-Fi...") \
X(ST_NOWIFI,"No Wi-Fi: hold blue button","Geen wifi: houd blauw vast","Kein WLAN: Blau halten","Pas de Wi-Fi : tenir bleu","无Wi-Fi：长按蓝色键") \
X(ST_GET,   "Getting the weather...","Weer ophalen...","Wetter wird geladen...","Chargement météo...","正在获取天气...") \
X(ST_NONET, "No internet","Geen internet","Kein Internet","Pas d'Internet","没有网络") \
X(ST_PLACE, "Place not found, see setup","Plaats niet gevonden","Ort nicht gefunden","Lieu introuvable","找不到该地点") \
X(ST_RETRY, "No weather data, retrying","Geen weerdata, opnieuw...","Keine Wetterdaten...","Pas de données météo...","无天气数据，重试中") \
X(ST_VOICE, "Voice not available","Stem niet beschikbaar","Stimme nicht verfügbar","Voix indisponible","语音不可用") \
X(ST_SETUP, "Starting setup...","Instellen starten...","Einrichtung startet...","Configuration...","正在进入设置...") \
X(SU_SCAN,  "1. Scan code","1. Scan de code","1. Code scannen","1. Scannez","1. 扫描二维码") \
X(SU_JOIN,  "or join this Wi-Fi:","of kies dit wifi:","oder dieses WLAN:","ou ce Wi-Fi :","或连接此Wi-Fi：") \
X(SU_PASS,  "password:","wachtwoord:","Passwort:","mot de passe :","密码：") \
X(SU_OPEN,  "2. Then open","2. Open daarna","2. Dann öffnen","2. Puis ouvrez","2. 然后打开") \
X(SU_NEW,   "No Wi-Fi set up yet","Nog geen wifi","Noch kein WLAN","Wi-Fi non configuré","尚未设置Wi-Fi") \
X(SU_STOP,  "any button = quit","knop = stoppen","Taste = Ende","un bouton = quitter","按任意键退出") \
/* voice */ \
X(V_NODATA,"There is no weather data yet.","Er zijn nog geen weergegevens.","Es gibt noch keine Wetterdaten.","Il n'y a pas encore de données météo.","还没有天气数据。") \
X(V_PLACE, "Weather report for %s.","Weerbericht voor %s.","Wetterbericht für %s.","Bulletin météo pour %s.","%s天气预报。") \
X(V_NOW,   "It is %s degrees and feels like %s.","Het is %s graden en het voelt als %s.","Es sind %s Grad, gefühlt %s.","Il fait %s degrés, ressenti %s.","现在气温%s度，体感温度%s度。") \
X(V_TODAY, "Today the high is %s degrees and the low is %s.","Vandaag wordt het maximaal %s en minimaal %s graden.","Heute liegen die Werte zwischen %s und %s Grad.","Aujourd'hui, maximum %s degrés et minimum %s.","今天最高%s度，最低%s度。") \
X(V_WIND,  "The wind is %s, force %d.","De wind komt uit het %s, kracht %d.","Der Wind kommt aus %s, Stärke %d.","Le vent vient %s, force %d.","%s风%d级。") \
X(V_HUM,   "The humidity is %d percent.","De luchtvochtigheid is %d procent.","Die Luftfeuchtigkeit beträgt %d Prozent.","L'humidité est de %d pour cent.","湿度百分之%d。") \
X(V_RAIN,  "Expected rain today: %s millimetres.","Vandaag verwachten we %s millimeter regen.","Heute werden %s Millimeter Regen erwartet.","Pluie prévue aujourd'hui : %s millimètres.","今天预计降雨%s毫米。") \
X(V_DRY,   "No rain is expected today.","Vandaag blijft het droog.","Heute bleibt es trocken.","Pas de pluie prévue aujourd'hui.","今天预计没有雨。") \
X(V_WARN,  "Heads up: ","Let op: ","Achtung: ","Attention : ","请注意：") \
X(V_TOM,   "Tomorrow: %s, between %s and %s degrees.","Morgen: %s, tussen %s en %s graden.","Morgen: %s, zwischen %s und %s Grad.","Demain : %s, entre %s et %s degrés.","明天：%s，%s到%s度。") \
X(V_MINUS, "minus ","min ","minus ","moins ","零下") \
X(V_KMH,   "kilometres per hour","kilometer per uur","Kilometer pro Stunde","kilomètres heure","公里每小时") \
X(V_MM,    " millimetres"," millimeter"," Millimeter"," millimètres","毫米") \
X(V_POINT, " point ",",",",",",","点") \
X(V_K0, "north","noorden","Norden","du nord","北") \
X(V_K1, "north east","noordoosten","Nordosten","du nord-est","东北") \
X(V_K2, "east","oosten","Osten","de l'est","东") \
X(V_K3, "south east","zuidoosten","Südosten","du sud-est","东南") \
X(V_K4, "south","zuiden","Süden","du sud","南") \
X(V_K5, "south west","zuidwesten","Südwesten","du sud-ouest","西南") \
X(V_K6, "west","westen","Westen","de l'ouest","西") \
X(V_K7, "north west","noordwesten","Nordwesten","du nord-ouest","西北") \
/* setup page */ \
X(S_SSID, "Wi-Fi network","Wifi-netwerk","WLAN-Netzwerk","Réseau Wi-Fi","Wi-Fi网络") \
X(S_SCAN, "Search for networks again","Opnieuw netwerken zoeken","Netzwerke erneut suchen","Chercher à nouveau les réseaux","重新搜索网络") \
X(S_PASS, "Wi-Fi password","Wifi-wachtwoord","WLAN-Passwort","Mot de passe Wi-Fi","Wi-Fi密码") \
X(S_KEEP, "leave empty to keep","leeg laten = ongewijzigd","leer lassen = unverändert","laisser vide pour conserver","留空则不变") \
X(S_PLACE,"Place","Plaats","Ort","Lieu","地点") \
X(S_LOOKUP,"The coordinates are looked up for you.","De coördinaten worden voor je opgezocht.","Die Koordinaten werden automatisch gesucht.","Les coordonnées sont recherchées pour vous.","坐标会自动查找。") \
X(S_EXACT,"Exact coordinates (optional)","Exacte coördinaten (optioneel)","Genaue Koordinaten (optional)","Coordonnées exactes (facultatif)","精确坐标（可选）") \
X(S_LAT,  "Latitude","Breedtegraad","Breitengrad","Latitude","纬度") \
X(S_LON,  "Longitude","Lengtegraad","Längengrad","Longitude","经度") \
X(S_VOL,  "Voice volume","Volume van de stem","Lautstärke der Stimme","Volume de la voix","语音音量") \
X(S_V0,   "Low","Zacht","Leise","Faible","低") \
X(S_V1,   "Normal","Normaal","Normal","Normal","中") \
X(S_V2,   "Loud","Luid","Laut","Fort","高") \
X(S_MOVE, "Wake up when moved (on battery)","Wakker worden bij beweging (op accu)","Bei Bewegung aufwachen (Akku)","Réveil au mouvement (sur batterie)","移动时唤醒（使用电池时）") \
X(S_AUTO, "Change pages automatically","Pagina's automatisch wisselen","Seiten automatisch wechseln","Changer de page automatiquement","自动切换页面") \
X(S_CODE, "New access code (8-32 letters or digits)","Nieuwe toegangscode (8-32 letters of cijfers)","Neuer Zugangscode (8-32 Buchstaben oder Ziffern)","Nouveau code d'accès (8 à 32 lettres ou chiffres)","新访问码（8-32位字母或数字）") \
X(S_CODEX,"Password of the setup network and of this page (user name: admin).","Wachtwoord van het instelnetwerk en van deze pagina (gebruikersnaam: admin).","Passwort des Einrichtungsnetzwerks und dieser Seite (Benutzername: admin).","Mot de passe du réseau de configuration et de cette page (utilisateur : admin).","设置网络和本页面的密码（用户名：admin）。") \
X(S_SAVE, "Save and restart","Opslaan en herstarten","Speichern und neu starten","Enregistrer et redémarrer","保存并重启") \
X(S_RESET,"Factory reset","Fabrieksinstellingen","Werkseinstellungen","Réinitialiser","恢复出厂设置") \
X(S_SURE, "Erase all settings?","Alle instellingen wissen?","Alle Einstellungen löschen?","Effacer tous les réglages ?","清除所有设置？") \
X(S_BACK, "Back","Terug","Zurück","Retour","返回") \
X(S_SAVED,"Saved. WeatherStick is restarting.","Opgeslagen. WeatherStick herstart.","Gespeichert. WeatherStick startet neu.","Enregistré. WeatherStick redémarre.","已保存，WeatherStick正在重启。") \
X(S_ERASED,"Settings erased. WeatherStick is restarting.","Instellingen gewist. WeatherStick herstart.","Einstellungen gelöscht. WeatherStick startet neu.","Réglages effacés. WeatherStick redémarre.","设置已清除，WeatherStick正在重启。") \
X(E_SSID, "Invalid network name.","Ongeldige netwerknaam.","Ungültiger Netzwerkname.","Nom de réseau non valide.","网络名称无效。") \
X(E_PASS, "The Wi-Fi password is too long.","Het wifi-wachtwoord is te lang.","Das WLAN-Passwort ist zu lang.","Le mot de passe Wi-Fi est trop long.","Wi-Fi密码太长。") \
X(E_CODE, "The access code must be 8 to 32 letters or digits.","De toegangscode moet 8 tot 32 letters of cijfers zijn.","Der Zugangscode muss 8 bis 32 Buchstaben oder Ziffern haben.","Le code d'accès doit avoir 8 à 32 lettres ou chiffres.","访问码必须为8到32位字母或数字。") \
X(E_PLACE,"Enter a place.","Vul een plaats in.","Bitte einen Ort eingeben.","Indiquez un lieu.","请输入地点。") \
X(E_COORD,"Invalid coordinates.","Ongeldige coördinaten.","Ungültige Koordinaten.","Coordonnées non valides.","坐标无效。")

#define X(id, en, nl, de, fr, zh) T_##id,
enum TextId : uint16_t { TEXTS T_COUNT };
#undef X
const char* T(int id);
