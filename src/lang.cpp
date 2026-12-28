// Translations of the mod's own text. Columns: English, German, French, Italian, Spanish,
// Portuguese (Brazil), Polish, Russian, Ukrainian, Turkish, Japanese, Korean, Simplified Chinese,
// Traditional Chinese, Thai. Only plain ASCII punctuation and quotes, which every game font has.
// Built with /utf-8: the literals are UTF-8, as the game's UI text is.

#include "lang.h"

#include <windows.h>

#include <cstdio>
#include <cstring>

namespace umm_lang {
namespace {

constexpr int kLangs = static_cast<int>(Lang::Count);
using Row = const char* [kLangs];

// clang-format off
const Row kTable[] = {
    // MapKeyTitle
    {"MAP KEY & FILTERS", "KARTENLEGENDE & FILTER", "LEGENDE & FILTRES", "LEGENDA & FILTRI", "LEYENDA Y FILTROS",
     "LEGENDA E FILTROS", "LEGENDA I FILTRY", "ЛЕГЕНДА И ФИЛЬТРЫ", "ЛЕГЕНДА Й ФІЛЬТРИ", "LEJANT & FİLTRELER",
     "凡例とフィルター", "범례 및 필터", "图例与筛选", "圖例與篩選", "คำอธิบายและตัวกรอง"},
    // Find
    {"FIND", "SUCHEN", "CHERCHER", "CERCA", "BUSCAR", "BUSCAR", "SZUKAJ", "ПОИСК", "ПОШУК", "ARA",
     "検索", "검색", "搜索", "搜尋", "ค้นหา"},
    // FindTitle
    {"Find", "Suchen", "Chercher", "Cerca", "Buscar", "Buscar", "Szukaj", "Поиск", "Пошук", "Ara",
     "検索", "검색", "搜索", "搜尋", "ค้นหา"},
    // Cancel
    {"Cancel", "Abbrechen", "Annuler", "Annulla", "Cancelar", "Cancelar", "Anuluj", "Отмена", "Скасувати", "İptal",
     "キャンセル", "취소", "取消", "取消", "ยกเลิก"},
    // ShowAll
    {"SHOW ALL", "ALLE ZEIGEN", "TOUT AFFICHER", "MOSTRA TUTTO", "MOSTRAR TODO", "MOSTRAR TUDO", "POKAŻ WSZYSTKO",
     "ПОКАЗАТЬ ВСЁ", "ПОКАЗАТИ ВСЕ", "HEPSİNİ GÖSTER", "すべて表示", "모두 표시", "全部显示", "全部顯示", "แสดงทั้งหมด"},
    // HideAll
    {"HIDE ALL", "ALLE AUSBLENDEN", "TOUT MASQUER", "NASCONDI TUTTO", "OCULTAR TODO", "OCULTAR TUDO", "UKRYJ WSZYSTKO",
     "СКРЫТЬ ВСЁ", "СХОВАТИ ВСЕ", "HEPSİNİ GİZLE", "すべて非表示", "모두 숨기기", "全部隐藏", "全部隱藏", "ซ่อนทั้งหมด"},
    // Fog
    {"FOG:", "NEBEL:", "BRUME :", "NEBBIA:", "NIEBLA:", "NÉVOA:", "MGŁA:", "ТУМАН:", "ТУМАН:", "SİS:",
     "霧:", "안개:", "迷雾:", "迷霧:", "หมอก:"},
    // FogExplored
    {"EXPLORED", "ERKUNDET", "EXPLORÉ", "ESPLORATO", "EXPLORADO", "EXPLORADO", "ODKRYTE", "ИЗУЧЕНО", "ДОСЛІДЖЕНО",
     "KEŞFEDİLEN", "探索済み", "탐험함", "已探索", "已探索", "สำรวจแล้ว"},
    // FogHybrid
    {"HYBRID", "HYBRID", "HYBRIDE", "IBRIDO", "HÍBRIDO", "HÍBRIDO", "HYBRYDA", "ГИБРИД", "ГІБРИД", "KARMA",
     "ハイブリッド", "혼합", "混合", "混合", "ผสม"},
    // FogRevealAll
    {"REVEAL ALL", "ALLES AUFDECKEN", "TOUT RÉVÉLER", "RIVELA TUTTO", "REVELAR TODO", "REVELAR TUDO", "ODKRYJ WSZYSTKO",
     "ВСЯ КАРТА", "ВСЯ МАПА", "TÜMÜNÜ AÇ", "全て表示", "전체 공개", "全部揭示", "全部揭示", "เปิดทั้งหมด"},
    // On
    {"ON", "AN", "OUI", "SÌ", "SÍ", "SIM", "WŁ.", "ВКЛ", "ТАК", "AÇIK", "オン", "켜짐", "开", "開", "เปิด"},
    // Off
    {"OFF", "AUS", "NON", "NO", "NO", "NÃO", "WYŁ.", "ВЫКЛ", "НІ", "KAPALI", "オフ", "꺼짐", "关", "關", "ปิด"},
    // CatFastTravel
    {"FAST TRAVEL & ALTARS", "SCHNELLREISE & ALTÄRE", "VOYAGE RAPIDE & AUTELS", "VIAGGIO RAPIDO E ALTARI",
     "VIAJE RÁPIDO Y ALTARES", "VIAGEM RÁPIDA E ALTARES", "SZYBKA PODRÓŻ I OŁTARZE", "ПЕРЕМЕЩЕНИЕ И АЛТАРИ",
     "ШВИДКА ПОДОРОЖ І ВІВТАРІ", "HIZLI SEYAHAT & SUNAKLAR", "ファストトラベルと祭壇", "빠른 이동 및 제단",
     "快速旅行与祭坛", "快速旅行與祭壇", "เดินทางด่วนและแท่นบูชา"},
    // CatShroud
    {"SHROUD & VAULTS", "NEBEL & GEWÖLBE", "BRUME & CAVEAUX", "COLTRE E CRIPTE", "BRUMA Y CÁMARAS", "BRUMA E CÂMARAS",
     "MGŁA I KRYPTY", "ПЕЛЕНА И ХРАНИЛИЩА", "ПЕЛЕНА Й СХОВИЩА", "SİS & MAHZENLER", "シュラウドと宝物庫",
     "장막 및 금고", "雾霭与宝库", "霧靄與寶庫", "ม่านหมอกและห้องนิรภัย"},
    // CatWorld
    {"WORLD & RESOURCES", "WELT & RESSOURCEN", "MONDE & RESSOURCES", "MONDO E RISORSE", "MUNDO Y RECURSOS",
     "MUNDO E RECURSOS", "ŚWIAT I ZASOBY", "МИР И РЕСУРСЫ", "СВІТ І РЕСУРСИ", "DÜNYA & KAYNAKLAR",
     "ワールドと資源", "월드 및 자원", "世界与资源", "世界與資源", "โลกและทรัพยากร"},
    // CatQuests
    {"QUESTS & RUMORS", "QUESTS & GERÜCHTE", "QUÊTES & RUMEURS", "MISSIONI E VOCI", "MISIONES Y RUMORES",
     "MISSÕES E RUMORES", "ZADANIA I PLOTKI", "ЗАДАНИЯ И СЛУХИ", "ЗАВДАННЯ Й ЧУТКИ", "GÖREVLER & SÖYLENTİLER",
     "クエストと噂", "퀘스트 및 소문", "任务与传闻", "任務與傳聞", "เควสต์และข่าวลือ"},
    // CatCustomPins
    {"CUSTOM PINS", "EIGENE MARKIERUNGEN", "REPÈRES PERSO", "SEGNALINI PERSONALI", "MARCADORES PROPIOS",
     "MARCADORES PRÓPRIOS", "WŁASNE ZNACZNIKI", "СВОИ МЕТКИ", "ВЛАСНІ МІТКИ", "ÖZEL İŞARETLER", "カスタムピン",
     "사용자 핀", "自定义标记", "自訂標記", "หมุดที่กำหนดเอง"},
    // AncientSpire
    {"Ancient Spire", "Uralter Turm", "Flèche ancienne", "Guglia antica", "Aguja antigua", "Torre ancestral",
     "Starożytna iglica", "Древний шпиль", "Давній шпиль", "Kadim Kule", "古代の尖塔", "고대 첨탑", "古代尖塔",
     "古代尖塔", "ยอดหอโบราณ"},
    // FlameAltarHome
    {"Flame Altar (Home)", "Flammenaltar (Zuhause)", "Autel de la Flamme (maison)", "Altare della Fiamma (casa)",
     "Altar de la Llama (hogar)", "Altar da Chama (lar)", "Ołtarz Płomienia (dom)", "Алтарь пламени (дом)",
     "Вівтар полум'я (дім)", "Alev Sunağı (Ev)", "炎の祭壇 (拠点)", "불꽃 제단 (집)", "火焰祭坛 (家)", "火焰祭壇 (家)",
     "แท่นบูชาเปลวไฟ (บ้าน)"},
    // FlameSanctum
    {"Flame Sanctum", "Flammenheiligtum", "Sanctuaire de la Flamme", "Santuario della Fiamma", "Santuario de la Llama",
     "Santuário da Chama", "Sanktuarium Płomienia", "Святилище пламени", "Святилище полум'я", "Alev Tapınağı",
     "炎の聖域", "불꽃 성소", "火焰圣所", "火焰聖所", "วิหารเปลวไฟ"},
    // NightSanctum
    {"Night Sanctum", "Nachtheiligtum", "Sanctuaire nocturne", "Santuario notturno", "Santuario nocturno",
     "Santuário noturno", "Sanktuarium Nocy", "Ночное святилище", "Нічне святилище", "Gece Tapınağı", "夜の聖域",
     "밤의 성소", "夜之圣所", "夜之聖所", "วิหารรัตติกาล"},
    // GemForge
    {"Gem Forge", "Edelsteinschmiede", "Forge à gemmes", "Forgia delle gemme", "Forja de gemas", "Forja de gemas",
     "Kuźnia klejnotów", "Кузня самоцветов", "Кузня самоцвітів", "Mücevher Ocağı", "宝石の炉", "보석 대장간",
     "宝石熔炉", "寶石熔爐", "เตาหลอมอัญมณี"},
    // AncientObelisk
    {"Ancient Obelisk", "Uralter Obelisk", "Obélisque ancien", "Obelisco antico", "Obelisco antiguo",
     "Obelisco ancestral", "Starożytny obelisk", "Древний обелиск", "Давній обеліск", "Kadim Dikilitaş",
     "古代のオベリスク", "고대 오벨리스크", "古代方尖碑", "古代方尖碑", "เสาโอเบลิสก์โบราณ"},
    // WaterSource
    {"Water Source", "Wasserquelle", "Source d'eau", "Fonte d'acqua", "Fuente de agua", "Fonte de água",
     "Źródło wody", "Источник воды", "Джерело води", "Su Kaynağı", "水源", "수원", "水源", "水源", "แหล่งน้ำ"},
    // FastTravelPoint
    {"Fast Travel Point", "Schnellreisepunkt", "Point de voyage rapide", "Punto di viaggio rapido",
     "Punto de viaje rápido", "Ponto de viagem rápida", "Punkt szybkiej podróży", "Точка перемещения",
     "Точка швидкої подорожі", "Hızlı Seyahat Noktası", "ファストトラベル地点", "빠른 이동 지점", "快速旅行点",
     "快速旅行點", "จุดเดินทางด่วน"},
    // ElixirWell
    {"Elixir Well / Root", "Elixierquelle / Wurzel", "Puits d'élixir / Racine", "Pozzo d'elisir / Radice",
     "Pozo de elixir / Raíz", "Poço de elixir / Raiz", "Studnia eliksiru / Korzeń", "Колодец эликсира / Корень",
     "Криниця еліксиру / Корінь", "Eliksir Kuyusu / Kök", "エリクサーの泉 / 根", "엘릭서 우물 / 뿌리",
     "灵药之井 / 根", "靈藥之井 / 根", "บ่อยาอายุวัฒนะ / ราก"},
    // CatacombsTomb
    {"Catacombs / Tomb", "Katakomben / Grab", "Catacombes / Tombeau", "Catacombe / Tomba", "Catacumbas / Tumba",
     "Catacumbas / Tumba", "Katakumby / Grobowiec", "Катакомбы / Гробница", "Катакомби / Гробниця",
     "Yeraltı Mezarı / Türbe", "地下墓地 / 墓", "카타콤 / 무덤", "地下墓穴 / 陵墓", "地下墓穴 / 陵墓",
     "สุสานใต้ดิน / หลุมฝังศพ"},
    // AncientVault
    {"Ancient Vault", "Uraltes Gewölbe", "Caveau ancien", "Cripta antica", "Cámara antigua", "Câmara ancestral",
     "Starożytny skarbiec", "Древнее хранилище", "Давнє сховище", "Kadim Mahzen", "古代の宝物庫", "고대 금고",
     "古代宝库", "古代寶庫", "ห้องนิรภัยโบราณ"},
    // ShroudLair
    {"Shroud Lair", "Nebelhort", "Antre de la brume", "Covo della coltre", "Guarida de la bruma", "Covil da bruma",
     "Leże mgły", "Логово пелены", "Лігво пелени", "Sis İni", "シュラウドの巣", "장막 소굴", "雾霭巢穴", "霧靄巢穴",
     "รังม่านหมอก"},
    // HollowHalls
    {"Hollow Halls", "Hohle Hallen", "Salles creuses", "Sale cave", "Salas huecas", "Salões ocos", "Puste komnaty",
     "Полые залы", "Порожні зали", "Oyuk Salonlar", "虚ろな広間", "텅 빈 전당", "空洞大厅", "空洞大廳", "ห้องโถงกลวง"},
    // HiddenTomb
    {"Hidden Tomb", "Verborgenes Grab", "Tombeau caché", "Tomba nascosta", "Tumba oculta", "Tumba oculta",
     "Ukryty grobowiec", "Скрытая гробница", "Прихована гробниця", "Gizli Türbe", "隠された墓", "숨겨진 무덤",
     "隐秘陵墓", "隱密陵墓", "หลุมฝังศพลับ"},
    // GoldChest
    {"Gold Chest", "Goldtruhe", "Coffre en or", "Forziere d'oro", "Cofre de oro", "Baú de ouro", "Złota skrzynia",
     "Золотой сундук", "Золота скриня", "Altın Sandık", "金の宝箱", "금 상자", "金宝箱", "金寶箱", "หีบทอง"},
    // SilverChest
    {"Silver Chest", "Silbertruhe", "Coffre en argent", "Forziere d'argento", "Cofre de plata", "Baú de prata",
     "Srebrna skrzynia", "Серебряный сундук", "Срібна скриня", "Gümüş Sandık", "銀の宝箱", "은 상자", "银宝箱",
     "銀寶箱", "หีบเงิน"},
    // TownSettlement
    {"Town / Settlement", "Stadt / Siedlung", "Ville / Colonie", "Città / Insediamento", "Pueblo / Asentamiento",
     "Cidade / Povoado", "Miasto / Osada", "Город / Поселение", "Місто / Поселення", "Kasaba / Yerleşim",
     "町 / 集落", "마을 / 정착지", "城镇 / 聚落", "城鎮 / 聚落", "เมือง / ชุมชน"},
    // Farmstead
    {"Farmstead", "Gehöft", "Ferme", "Fattoria", "Granja", "Fazenda", "Gospodarstwo", "Ферма", "Хутір", "Çiftlik",
     "農場", "농장", "农庄", "農莊", "ฟาร์ม"},
    // SurvivorCamp
    {"Survivor Camp", "Überlebendenlager", "Camp de survivants", "Campo dei sopravvissuti",
     "Campamento de supervivientes", "Acampamento de sobreviventes", "Obóz ocalałych", "Лагерь выживших",
     "Табір уцілілих", "Hayatta Kalan Kampı", "生存者のキャンプ", "생존자 야영지", "幸存者营地", "倖存者營地",
     "ค่ายผู้รอดชีวิต"},
    // MineQuarry
    {"Mine / Quarry", "Mine / Steinbruch", "Mine / Carrière", "Miniera / Cava", "Mina / Cantera", "Mina / Pedreira",
     "Kopalnia / Kamieniołom", "Шахта / Карьер", "Шахта / Кар'єр", "Maden / Taş Ocağı", "鉱山 / 採石場",
     "광산 / 채석장", "矿井 / 采石场", "礦坑 / 採石場", "เหมือง / เหมืองหิน"},
    // CavePassage
    {"Cave Passage", "Höhlendurchgang", "Passage souterrain", "Passaggio in grotta", "Paso de cueva",
     "Passagem de caverna", "Przejście jaskiniowe", "Пещерный проход", "Печерний прохід", "Mağara Geçidi",
     "洞窟の通路", "동굴 통로", "洞穴通道", "洞穴通道", "ทางผ่านถ้ำ"},
    // EnemyEncampment
    {"Enemy Encampment", "Feindliches Lager", "Campement ennemi", "Accampamento nemico", "Campamento enemigo",
     "Acampamento inimigo", "Obóz wroga", "Вражеский лагерь", "Ворожий табір", "Düşman Karargâhı", "敵の野営地",
     "적 야영지", "敌方营地", "敵方營地", "ค่ายศัตรู"},
    // BalefireGarrison
    {"Balefire Garrison", "Unheilsfeuer-Garnison", "Garnison du feu maudit", "Guarnigione del fuoco funesto",
     "Guarnición de fuego funesto", "Guarnição do fogo funesto", "Garnizon złowrogiego ognia",
     "Гарнизон зловещего огня", "Гарнізон зловісного вогню", "Uğursuz Ateş Garnizonu", "凶火の駐屯地",
     "흉화 주둔지", "凶火驻地", "凶火駐地", "ป้อมไฟอัปมงคล"},
    // MainQuest
    {"Main Quest", "Hauptquest", "Quête principale", "Missione principale", "Misión principal", "Missão principal",
     "Zadanie główne", "Основное задание", "Основне завдання", "Ana Görev", "メインクエスト", "메인 퀘스트",
     "主线任务", "主線任務", "เควสต์หลัก"},
    // SideQuest
    {"Side Quest", "Nebenquest", "Quête secondaire", "Missione secondaria", "Misión secundaria", "Missão secundária",
     "Zadanie poboczne", "Побочное задание", "Побічне завдання", "Yan Görev", "サイドクエスト", "사이드 퀘스트",
     "支线任务", "支線任務", "เควสต์รอง"},
    // MissedQuests
    {"Missed Quests", "Verpasste Quests", "Quêtes manquées", "Missioni perse", "Misiones perdidas", "Missões perdidas",
     "Pominięte zadania", "Пропущенные задания", "Пропущені завдання", "Kaçırılan Görevler", "未参加のクエスト", "놓친 퀘스트",
     "错过的任务", "錯過的任務", "เควสต์ที่พลาดไป"},
    // CompletedQuests
    {"Completed Quests", "Abgeschlossene Quests", "Quêtes terminées", "Missioni completate", "Misiones completadas",
     "Missões concluídas", "Ukończone zadania", "Завершённые задания", "Завершені завдання", "Tamamlanan Görevler",
     "完了したクエスト", "완료된 퀘스트", "已完成任务", "已完成任務", "เควสต์ที่เสร็จแล้ว"},
    // LoreRumor
    {"Lore Rumor (?)", "Gerücht (?)", "Rumeur (?)", "Voce (?)", "Rumor (?)", "Rumor (?)", "Plotka (?)", "Слух (?)",
     "Чутка (?)", "Söylenti (?)", "噂 (?)", "소문 (?)", "传闻 (?)", "傳聞 (?)", "ข่าวลือ (?)"},
    // PlayerGrave
    {"Player Grave", "Spielergrab", "Tombe de joueur", "Tomba del giocatore", "Tumba de jugador", "Túmulo de jogador",
     "Grób gracza", "Могила игрока", "Могила гравця", "Oyuncu Mezarı", "プレイヤーの墓", "플레이어 무덤", "玩家墓碑",
     "玩家墓碑", "หลุมศพผู้เล่น"},
    // OtherPlayers
    {"Other Players", "Andere Spieler", "Autres joueurs", "Altri giocatori", "Otros jugadores", "Outros jogadores",
     "Inni gracze", "Другие игроки", "Інші гравці", "Diğer Oyuncular", "他のプレイヤー", "다른 플레이어", "其他玩家",
     "其他玩家", "ผู้เล่นอื่น"},
    // GoldSarcophagus
    {"Gold Sarcophagus", "Goldsarkophag", "Sarcophage en or", "Sarcofago d'oro", "Sarcófago de oro",
     "Sarcófago de ouro", "Złoty sarkofag", "Золотой саркофаг", "Золотий саркофаг", "Altın Lahit", "金の石棺",
     "금 석관", "金石棺", "金石棺", "โลงศพทอง"},
    // SilverSarcophagus
    {"Silver Sarcophagus", "Silbersarkophag", "Sarcophage en argent", "Sarcofago d'argento", "Sarcófago de plata",
     "Sarcófago de prata", "Srebrny sarkofag", "Серебряный саркофаг", "Срібний саркофаг", "Gümüş Lahit", "銀の石棺",
     "은 석관", "银石棺", "銀石棺", "โลงศพเงิน"},
    // ChestLocked (appended to a chest name)
    {" (Locked)", " (verschlossen)", " (verrouillé)", " (chiuso)", " (cerrado)", " (trancado)", " (zamknięta)",
     " (заперт)", " (замкнено)", " (kilitli)", " (施錠)", " (잠김)", " (已上锁)", " (已上鎖)", " (ล็อก)"},
    // CustomPin
    {"Custom Pin", "Eigene Markierung", "Repère perso", "Segnalino personale", "Marcador propio", "Marcador próprio",
     "Własny znacznik", "Своя метка", "Власна мітка", "Özel İşaret", "カスタムピン", "사용자 핀", "自定义标记",
     "自訂標記", "หมุดที่กำหนดเอง"},
    // MapLocation
    {"Map Location", "Kartenort", "Lieu", "Luogo", "Lugar", "Local", "Miejsce", "Место", "Місце", "Konum", "地点",
     "장소", "地点", "地點", "สถานที่"},
    // OtherPlayer
    {"Other Player", "Anderer Spieler", "Autre joueur", "Altro giocatore", "Otro jugador", "Outro jogador",
     "Inny gracz", "Другой игрок", "Інший гравець", "Diğer Oyuncu", "他のプレイヤー", "다른 플레이어", "其他玩家",
     "其他玩家", "ผู้เล่นอื่น"},
    // TypeToSearch
    {"Type to search", "Tippen zum Suchen", "Tapez pour chercher", "Scrivi per cercare", "Escribe para buscar",
     "Digite para buscar", "Wpisz, aby szukać", "Введите для поиска", "Введіть для пошуку", "Aramak için yazın",
     "入力して検索", "입력하여 검색", "输入以搜索", "輸入以搜尋", "พิมพ์เพื่อค้นหา"},
    // MatchesFmt (%zu; English uses its own plural instead)
    {"%zu matches", "Treffer: %zu", "Résultats : %zu", "Risultati: %zu", "Resultados: %zu", "Resultados: %zu",
     "Wyniki: %zu", "Найдено: %zu", "Знайдено: %zu", "Sonuç: %zu", "一致: %zu", "결과: %zu", "匹配: %zu", "符合: %zu",
     "พบ: %zu"},
    // HiddenFmt (%d)
    {" (%d hidden)", " (%d ausgeblendet)", " (%d masqués)", " (%d nascosti)", " (%d ocultos)", " (%d ocultos)",
     " (ukryte: %d)", " (скрыто: %d)", " (приховано: %d)", " (%d gizli)", " (非表示 %d)", " (숨김 %d)", " (隐藏 %d)",
     " (隱藏 %d)", " (ซ่อน %d)"},
    // FiltersFmt (%s = On / Off)
    {"F2: Filters [%s]", "F2: Filter [%s]", "F2 : Filtres [%s]", "F2: Filtri [%s]", "F2: Filtros [%s]",
     "F2: Filtros [%s]", "F2: Filtry [%s]", "F2: Фильтры [%s]", "F2: Фільтри [%s]", "F2: Filtreler [%s]",
     "F2: フィルター [%s]", "F2: 필터 [%s]", "F2: 筛选 [%s]", "F2: 篩選 [%s]", "F2: ตัวกรอง [%s]"},
    // AllMatchingFmt (%zu)
    {"All Matching Places (%zu) - Zoom to fit", "Alle Treffer (%zu) - Einpassen", "Tous les lieux (%zu) - Ajuster",
     "Tutti i luoghi (%zu) - Adatta", "Todos los lugares (%zu) - Ajustar", "Todos os locais (%zu) - Ajustar",
     "Wszystkie miejsca (%zu) - Dopasuj", "Все места (%zu) - Показать все", "Усі місця (%zu) - Показати всі",
     "Tüm yerler (%zu) - Sığdır", "一致する全地点 (%zu) - 全体表示", "모든 장소 (%zu) - 전체 보기",
     "所有匹配地点 (%zu) - 全部显示", "所有符合地點 (%zu) - 全部顯示", "สถานที่ทั้งหมด (%zu) - ซูมให้พอดี"},
    // AllNamedFmt (%s name, %zu count)
    {"All \"%s\" (%zu) - Zoom to fit", "Alle \"%s\" (%zu) - Einpassen", "Tous \"%s\" (%zu) - Ajuster",
     "Tutti \"%s\" (%zu) - Adatta", "Todos \"%s\" (%zu) - Ajustar", "Todos \"%s\" (%zu) - Ajustar",
     "Wszystkie \"%s\" (%zu) - Dopasuj", "Все \"%s\" (%zu) - Показать все", "Усі \"%s\" (%zu) - Показати всі",
     "Tüm \"%s\" (%zu) - Sığdır", "すべての \"%s\" (%zu) - 全体表示", "모든 \"%s\" (%zu) - 전체 보기",
     "所有 \"%s\" (%zu) - 全部显示", "所有 \"%s\" (%zu) - 全部顯示", "\"%s\" ทั้งหมด (%zu) - ซูมให้พอดี"},
    // ZeroVisibleFmt (%d)
    {"0 visible (%d hidden) - F2/Enter to show", "0 sichtbar (%d ausgeblendet) - F2/Enter zum Anzeigen",
     "0 visible (%d masqués) - F2/Entrée pour afficher", "0 visibili (%d nascosti) - F2/Invio per mostrare",
     "0 visibles (%d ocultos) - F2/Intro para mostrar", "0 visíveis (%d ocultos) - F2/Enter para mostrar",
     "0 widocznych (ukryte: %d) - F2/Enter, aby pokazać", "0 видно (скрыто: %d) - F2/Enter, чтобы показать",
     "0 видно (приховано: %d) - F2/Enter, щоб показати", "0 görünür (%d gizli) - göstermek için F2/Enter",
     "表示 0 (非表示 %d) - F2/Enterで表示", "표시 0 (숨김 %d) - F2/Enter로 표시", "可见 0 (隐藏 %d) - 按 F2/Enter 显示",
     "可見 0 (隱藏 %d) - 按 F2/Enter 顯示", "แสดง 0 (ซ่อน %d) - กด F2/Enter เพื่อแสดง"},
    // LockedTag
    {" [Locked]", " [Gesperrt]", " [Verrouillé]", " [Bloccato]", " [Bloqueado]", " [Bloqueado]", " [Zablokowane]",
     " [Закрыто]", " [Закрито]", " [Kilitli]", " [未解放]", " [잠김]", " [未解锁]", " [未解鎖]", " [ล็อก]"},
    // HiddenTag
    {" [Hidden]", " [Ausgeblendet]", " [Masqué]", " [Nascosto]", " [Oculto]", " [Oculto]", " [Ukryte]", " [Скрыто]",
     " [Приховано]", " [Gizli]", " [非表示]", " [숨김]", " [已隐藏]", " [已隱藏]", " [ซ่อน]"},
    // Day
    {"Day", "Tag", "Jour", "Giorno", "Día", "Dia", "Dzień", "День", "День", "Gündüz", "昼", "낮", "白天", "白天",
     "กลางวัน"},
    // Dawn
    {"Dawn", "Morgen", "Aube", "Alba", "Amanecer", "Amanhecer", "Świt", "Рассвет", "Світанок", "Şafak",
     "夜明け", "새벽", "黎明", "黎明", "รุ่งอรุณ"},
    // Dusk
    {"Dusk", "Abend", "Crépuscule", "Tramonto", "Atardecer", "Entardecer", "Zmierzch", "Сумерки", "Сутінки",
     "Akşam", "夕暮れ", "황혼", "黄昏", "黃昏", "พลบค่ำ"},
    // Night
    {"Night", "Nacht", "Nuit", "Notte", "Noche", "Noite", "Noc", "Ночь", "Ніч", "Gece", "夜", "밤", "夜晚", "夜晚",
     "กลางคืน"},
    // ZoomFmt (%s = 1.5x)
    {"Zoom: %s", "Zoom: %s", "Zoom : %s", "Zoom: %s", "Zoom: %s", "Zoom: %s", "Zoom: %s", "Зум: %s",
     "Зум: %s", "Zoom: %s", "ズーム: %s", "확대: %s", "缩放: %s", "縮放: %s", "ซูม: %s"},
    // Terrain
    {"Terrain", "Gelände", "Terrain", "Terreno", "Terreno", "Terreno", "Teren", "Рельеф",
     "Рельєф", "Arazi", "地形", "지형", "地形", "地形", "ภูมิประเทศ"},
    // CompassN, CompassS, CompassW, CompassE
    {"N", "N", "N", "N", "N", "N", "N", "С", "Пн", "K", "北", "북", "北", "北", "N"},
    {"S", "S", "S", "S", "S", "S", "S", "Ю", "Пд", "G", "南", "남", "南", "南", "S"},
    {"W", "W", "O", "O", "O", "O", "W", "З", "Зх", "B", "西", "서", "西", "西", "W"},
    {"E", "O", "E", "E", "E", "L", "E", "В", "Сх", "D", "東", "동", "东", "東", "E"},
    // Pins
    {"PINS:", "PINS:", "REPÈRES :", "PIN:", "PINES:", "PINOS:", "ZNACZNIKI:", "МЕТКИ:", "МІТКИ:", "PİNLER:",
     "ピン:", "핀:", "标记:", "標記:", "หมุด:"},
    // SettingsTitle
    {"SETTINGS", "EINSTELLUNGEN", "PARAMÈTRES", "IMPOSTAZIONI", "AJUSTES", "CONFIGURAÇÕES", "USTAWIENIA",
     "НАСТРОЙКИ", "НАЛАШТУВАННЯ", "AYARLAR", "設定", "설정", "设置", "設定", "การตั้งค่า"},
    // PinSize
    {"Custom Marker Size", "Größe eigener Marker", "Taille des repères", "Dimensione segnalini", "Tamaño de marcadores",
     "Tamanho dos marcadores", "Rozmiar znaczników", "Размер меток", "Розмір міток", "İşaret Boyutu",
     "マーカーサイズ", "마커 크기", "自定义标记大小", "自訂標記大小", "ขนาดหมุด"},
    // ShowMinimap
    {"Show Minimap", "Minikarte zeigen", "Afficher la minicarte", "Mostra minimappa", "Mostrar minimapa",
     "Mostrar minimapa", "Pokaż minimapę", "Показать миникарту", "Показати мінімапу", "Mini Haritayı Göster",
     "ミニマップ表示", "미니맵 표시", "显示小地图", "顯示小地圖", "แสดงแผนที่ย่อ"},
    // MinimapTerrain
    {"Minimap Terrain", "Minikarte Gelände", "Terrain minicarte", "Terreno minimappa", "Terreno del minimapa",
     "Terreno do minimapa", "Teren minimapy", "Рельеф миникарты", "Рельєф мінімапи", "Mini Harita Arazisi",
     "ミニマップ地形", "미니맵 지형", "小地图地形", "小地圖地形", "ภูมิประเทศแผนที่ย่อ"},
    // ClockIcon
    {"Minimap Icon", "Minikarte Symbol", "Icône minicarte", "Icona minimappa", "Icono del minimapa",
     "Ícone do minimapa", "Ikona minimapy", "Значок миникарты", "Значок мінімапи", "Mini Harita Simgesi",
     "ミニマップアイコン", "미니맵 아이콘", "小地图图标", "小地圖圖示", "ไอคอนแผนที่ย่อ"},
    // SunMoon
    {"Sun / Moon", "Sonne / Mond", "Soleil / Lune", "Sole / Luna", "Sol / Luna", "Sol / Lua", "Słońce / Księżyc",
     "Солнце / Луна", "Сонце / Місяць", "Güneş / Ay", "太陽 / 月", "해 / 달", "日月", "日月", "อาทิตย์ / จันทร์"},
    // Weather
    {"Weather", "Wetter", "Météo", "Meteo", "Clima", "Clima", "Pogoda", "Погода", "Погода", "Hava Durumu",
     "天気", "날씨", "天气", "天氣", "สภาพอากาศ"},
    // LootedChests: Settings, how looted chests, read lore notes and beaten bosses show
    {"Looted / Read / Beaten", "Geplündert / Gelesen / Besiegt", "Pillé / Lu / Vaincu",
     "Saccheggiato / Letto / Sconfitto", "Saqueado / Leído / Derrotado", "Saqueado / Lido / Derrotado",
     "Splądrowane / Przeczytane / Pokonane", "Разграблено / Прочитано / Побеждено",
     "Пограбовано / Прочитано / Переможено", "Yağmalandı / Okundu / Yenildi", "回収済み / 既読 / 撃破済み",
     "약탈함 / 읽음 / 처치함", "已搜刮 / 已读 / 已击败", "已搜刮 / 已讀 / 已擊敗", "ปล้นแล้ว / อ่านแล้ว / ชนะแล้ว"},
    // Hide
    {"Hide", "Ausblenden", "Masquer", "Nascondi", "Ocultar", "Ocultar", "Ukryj", "Скрыть", "Сховати", "Gizle",
     "非表示", "숨김", "隐藏", "隱藏", "ซ่อน"},
    // GreyedOut
    {"Grayed Out", "Ausgegraut", "Grisé", "Oscurato", "Atenuado", "Acinzentado", "Wyszarzone", "Серый", "Сірий",
     "Soluk", "グレー表示", "회색 표시", "变灰", "變灰", "สีเทา"},
    // WeatherClear
    {"Clear", "Klar", "Dégagé", "Sereno", "Despejado", "Limpo", "Pogodnie", "Ясно", "Ясно", "Açık",
     "晴れ", "맑음", "晴朗", "晴朗", "แจ่มใส"},
    // WeatherRain
    {"Rain", "Regen", "Pluie", "Pioggia", "Lluvia", "Chuva", "Deszcz", "Дождь", "Дощ", "Yağmur",
     "雨", "비", "雨", "雨", "ฝนตก"},
    // WeatherStorm
    {"Storm", "Sturm", "Orage", "Tempesta", "Tormenta", "Tempestade", "Burza", "Гроза", "Гроза", "Fırtına",
     "嵐", "폭풍", "暴风雨", "暴風雨", "พายุ"},
    // WeatherSnow
    {"Snow", "Schnee", "Neige", "Neve", "Nieve", "Neve", "Śnieg", "Снег", "Сніг", "Kar",
     "雪", "눈", "雪", "雪", "หิมะ"},
    // WeatherFog
    {"Fog", "Nebel", "Brouillard", "Nebbia", "Niebla", "Neblina", "Mgła", "Туман", "Туман", "Sis",
     "霧", "안개", "雾", "霧", "หมอก"},
    // HintClearChest (the map's hint bar, with Ctrl + left click): mark or unmark what's clicked (a chest looted, a note
    // read, a boss beaten, a place done)
    {"Mark / Unmark", "Markieren / Aufheben", "Marquer / Démarquer", "Segna / Togli segno", "Marcar / Desmarcar",
     "Marcar / Desmarcar", "Oznacz / Odznacz", "Отметить / Снять", "Позначити / Зняти", "İşaretle / Kaldır",
     "マーク / 解除", "표시 / 해제", "标记 / 取消", "標記 / 取消", "ทำเครื่องหมาย / ยกเลิก"},
    // HintToggleKey (Tab): show or hide the Map Key panel
    {"Show/Hide Map Key", "Legende ein/aus", "Afficher/masquer légende", "Mostra/nascondi legenda",
     "Mostrar/ocultar leyenda", "Mostrar/ocultar legenda", "Pokaż/ukryj legendę", "Показать/скрыть легенду",
     "Показати/сховати легенду", "Lejantı göster/gizle", "凡例の表示切替", "범례 표시/숨기기",
     "显示/隐藏图例", "顯示/隱藏圖例", "แสดง/ซ่อนคำอธิบาย"},
    // HintFind (Shift+F): the Find button's text, in the hint bar's sentence case
    {"Find", "Suchen", "Chercher", "Cerca", "Buscar", "Buscar", "Szukaj", "Поиск", "Пошук", "Ara",
     "検索", "검색", "搜索", "搜尋", "ค้นหา"},
    // CtrlClick
    {"Ctrl+Click", "Strg+Klick", "Ctrl+Clic", "Ctrl+Clic", "Ctrl+Clic", "Ctrl+Clique", "Ctrl+Klik",
     "Ctrl+Клик", "Ctrl+Клік", "Ctrl+Tık", "Ctrl+クリック", "Ctrl+클릭", "Ctrl+点击", "Ctrl+點擊", "Ctrl+คลิก"},
    // CatMining
    {"MINING", "BERGBAU", "MINERAIS", "MINIERA", "MINERÍA", "MINERAÇÃO", "WYDOBYCIE", "ДОБЫЧА", "ВИДОБУТОК",
     "MADENCİLİK", "採掘", "채광", "采矿", "採礦", "การขุด"},
    // CatMaterials
    {"MATERIALS", "MATERIALIEN", "MATÉRIAUX", "MATERIALI", "MATERIALES", "MATERIAIS", "MATERIAŁY", "МАТЕРИАЛЫ",
     "МАТЕРІАЛИ", "MALZEMELER", "素材", "재료", "材料", "材料", "วัสดุ"},
    // CatPlants
    {"PLANTS", "PFLANZEN", "PLANTES", "PIANTE", "PLANTAS", "PLANTAS", "ROŚLINY", "РАСТЕНИЯ", "РОСЛИНИ", "BİTKİLER",
     "植物", "식물", "植物", "植物", "พืช"},
    // CatBait: fishing bait critters
    {"BAIT", "KÖDER", "APPÂTS", "ESCHE", "CEBOS", "ISCAS", "PRZYNĘTY", "НАЖИВКА", "НАЖИВКА", "YEM", "餌", "미끼",
     "鱼饵", "魚餌", "เหยื่อ"},
    // CatTrees
    {"TREES", "BÄUME", "ARBRES", "ALBERI", "ÁRBOLES", "ÁRVORES", "DRZEWA", "ДЕРЕВЬЯ", "ДЕРЕВА", "AĞAÇLAR", "木",
     "나무", "树木", "樹木", "ต้นไม้"},
    // CatCreatures: every creature's spawn points
    {"CREATURES", "KREATUREN", "CRÉATURES", "CREATURE", "CRIATURAS", "CRIATURAS", "STWORZENIA", "СУЩЕСТВА", "ІСТОТИ",
     "YARATIKLAR", "生き物", "생물", "生物", "生物", "สิ่งมีชีวิต"},
    // MinimapBorder
    {"Minimap Border", "Minikarte Rahmen", "Bordure minicarte", "Bordo minimappa", "Borde del minimapa",
     "Borda do minimapa", "Ramka minimapy", "Рамка миникарты", "Рамка мінімапи", "Mini Harita Çerçevesi",
     "ミニマップの枠", "미니맵 테두리", "小地图边框", "小地圖邊框", "ขอบแผนที่ย่อ"},
    // BorderOrnate
    {"Ornate", "Verziert", "Ornée", "Decorato", "Ornamentado", "Ornamentada", "Ozdobna", "Узорная", "Візерункова",
     "Süslü", "装飾", "장식", "华丽", "華麗", "ลวดลาย"},
    // BorderThin
    {"Thin", "Schmal", "Fine", "Sottile", "Fino", "Fina", "Cienka", "Тонкая", "Тонка", "İnce", "細い", "얇게", "细",
     "細", "บาง"},
    // MinimapInfoBar
    {"Minimap Info Bar", "Minikarte Infoleiste", "Barre d'infos minicarte", "Barra info minimappa",
     "Barra de info del minimapa", "Barra de info do minimapa", "Pasek info minimapy", "Инфопанель миникарты",
     "Інфопанель мінімапи", "Mini Harita Bilgi Çubuğu", "ミニマップ情報バー", "미니맵 정보 표시줄", "小地图信息栏",
     "小地圖資訊列", "แถบข้อมูลแผนที่ย่อ"},
    // MinimapRotation: north always up, or the map turning so the way you face is up
    {"Minimap Rotation", "Minikarte Drehung", "Rotation minicarte", "Rotazione minimappa", "Rotación del minimapa",
     "Rotação do minimapa", "Obrót minimapy", "Вращение миникарты", "Обертання мінімапи", "Mini Harita Dönüşü",
     "ミニマップの回転", "미니맵 회전", "小地图旋转", "小地圖旋轉", "การหมุนแผนที่ย่อ"},
    // NorthUp
    {"North Up", "Norden oben", "Nord en haut", "Nord in alto", "Norte arriba", "Norte acima", "Północ u góry",
     "Север сверху", "Північ угорі", "Kuzey yukarı", "北が上", "북쪽 위", "北朝上", "北朝上", "ทิศเหนือขึ้น"},
    // HeadingUp
    {"Facing Up", "Blickrichtung", "Direction en haut", "Direzione in alto", "Dirección arriba", "Direção acima",
     "Kierunek u góry", "По взгляду", "За поглядом", "Yön yukarı", "向きが上", "방향 위", "朝向朝上", "朝向朝上",
     "ทิศที่หันขึ้น"},
    // FilterLocks: the settings row for the Map Key's padlocks
    {"Filter Locks", "Filtersperren", "Verrous de filtre", "Blocchi filtri", "Bloqueos de filtros",
     "Bloqueios de filtro", "Blokady filtrów", "Блокировка фильтров", "Блокування фільтрів", "Filtre kilitleri",
     "フィルターのロック", "필터 잠금", "筛选锁定", "篩選鎖定", "ล็อกตัวกรอง"},
    // RemoveAllLocks
    {"Remove All", "Alle entfernen", "Tout retirer", "Rimuovi tutti", "Quitar todos", "Remover todos",
     "Usuń wszystkie", "Снять все", "Зняти всі", "Tümünü kaldır", "すべて解除", "모두 해제", "全部解除",
     "全部解除", "ปลดทั้งหมด"},
    // HoldForLocked: tooltip of Show All / Hide All
    {"Hold to bypass filter locks", "Halten, um Filtersperren zu umgehen", "Maintenir pour ignorer les verrous",
     "Tieni premuto per ignorare i blocchi", "Mantén pulsado para omitir bloqueos", "Segure para ignorar os bloqueios",
     "Przytrzymaj, aby pominąć blokady", "Удерживайте, чтобы обойти блокировки", "Утримуйте, щоб обійти блокування",
     "Kilitleri atlamak için basılı tutun", "長押しでロックを無視", "길게 눌러 잠금 무시", "长按以忽略锁定",
     "長按以忽略鎖定", "กดค้างเพื่อข้ามการล็อก"},
    // LockExempt: tooltip of a Map Key padlock
    {"Exempt from Show All / Hide All", "Von Alle zeigen / Alle ausblenden ausgenommen",
     "Exclu de Tout afficher / Tout masquer", "Escluso da Mostra tutto / Nascondi tutto",
     "Excluido de Mostrar todo / Ocultar todo", "Excluído de Mostrar tudo / Ocultar tudo",
     "Pomijany przez Pokaż wszystko / Ukryj wszystko", "Не меняется кнопками Показать всё / Скрыть всё",
     "Не змінюється кнопками Показати все / Сховати все", "Hepsini göster / Hepsini gizle bunu atlar",
     "すべて表示 / すべて非表示の対象外", "모두 표시 / 모두 숨기기에서 제외", "不受全部显示 / 全部隐藏影响",
     "不受全部顯示 / 全部隱藏影響", "ไม่ถูกเปลี่ยนโดยแสดงทั้งหมด / ซ่อนทั้งหมด"},
    // CompletedPlaces: settings row (places the game shows with a check mark)
    {"Completed Places", "Erledigte Orte", "Lieux terminés", "Luoghi completati", "Lugares completados",
     "Locais concluídos", "Ukończone miejsca", "Пройденные места", "Пройдені місця", "Tamamlanan yerler",
     "完了した場所", "완료한 장소", "已完成的地点", "已完成的地點", "สถานที่ที่สำเร็จแล้ว"},
    // Show
    {"Show", "Zeigen", "Afficher", "Mostra", "Mostrar", "Mostrar", "Pokaż", "Показать", "Показати", "Göster",
     "表示", "표시", "显示", "顯示", "แสดง"},
    // TimeFormat: settings row, 12-hour (1:00 PM) or 24-hour (13:00) clock
    {"Time Format", "Zeitformat", "Format de l'heure", "Formato ora", "Formato de hora", "Formato de hora",
     "Format czasu", "Формат времени", "Формат часу", "Saat biçimi", "時刻表示", "시간 형식", "时间格式", "時間格式",
     "รูปแบบเวลา"},
    // Advanced: the settings card's last section
    {"Advanced", "Erweitert", "Avancé", "Avanzate", "Avanzado", "Avançado", "Zaawansowane", "Дополнительно",
     "Додатково", "Gelişmiş", "詳細設定", "고급", "高级", "進階", "ขั้นสูง"},
    // ShowPosition: settings row, your position under the minimap (Y is the height)
    {"Position (X, Y, Z)", "Position (X, Y, Z)", "Position (X, Y, Z)", "Posizione (X, Y, Z)", "Posición (X, Y, Z)",
     "Posição (X, Y, Z)", "Pozycja (X, Y, Z)", "Позиция (X, Y, Z)", "Позиція (X, Y, Z)", "Konum (X, Y, Z)",
     "位置 (X, Y, Z)", "위치 (X, Y, Z)", "位置 (X, Y, Z)", "位置 (X, Y, Z)", "ตำแหน่ง (X, Y, Z)"},
    // AllRegions: Map Key > Region, no region picked
    {"All Regions", "Alle Regionen", "Toutes les régions", "Tutte le regioni", "Todas las regiones",
     "Todas as regiões", "Wszystkie regiony", "Все регионы", "Усі регіони", "Tüm bölgeler", "すべての地域", "모든 지역",
     "所有地区", "所有地區", "ทุกภูมิภาค"},
    // Dim: Map Key > Region, pins outside the region drawn faint (the other choice is Hide)
    {"Dim", "Abblenden", "Atténuer", "Attenua", "Atenuar", "Esmaecer", "Przyciemnij", "Приглушить", "Приглушити",
     "Soluklaştır", "薄く表示", "흐리게", "淡化", "淡化", "จาง"},
    // HintCopyPosition (middle click): the World Map hint bar, copies the X and Z under the cursor
    {"Copy X, Z", "X, Z kopieren", "Copier X, Z", "Copia X, Z", "Copiar X, Z", "Copiar X, Z", "Kopiuj X, Z",
     "Копировать X, Z", "Копіювати X, Z", "X, Z kopyala", "X, Z をコピー", "X, Z 복사", "复制 X, Z", "複製 X, Z",
     "คัดลอก X, Z"},
    // RegionFilter: Settings > Advanced, the Map Key's Region row (show one region, the rest dimmed or hidden)
    {"Region Filter", "Regionsfilter", "Filtre de région", "Filtro regione", "Filtro de región", "Filtro de região",
     "Filtr regionu", "Фильтр регионов", "Фільтр регіонів", "Bölge filtresi", "地域フィルター", "지역 필터", "地区筛选",
     "地區篩選", "ตัวกรองภูมิภาค"},
    // LevelAreas: Settings > Advanced, the World Map in the areas of the enemies' levels, each with its level
    {"Level Areas", "Levelgebiete", "Zones de niveau", "Aree di livello", "Zonas de nivel", "Áreas de nível",
     "Obszary poziomów", "Зоны уровней", "Зони рівнів", "Seviye bölgeleri", "レベル帯", "레벨 구역", "等级区域",
     "等級區域", "พื้นที่ตามเลเวล"},
    // TownPortals: Fast Travel & Altars row, the open portals of the Town Portal mod
    {"Town Portals", "Stadtportale", "Portails de ville", "Portali cittadini", "Portales de ciudad",
     "Portais da cidade", "Portale miejskie", "Городские порталы", "Міські портали", "Şehir Portalları",
     "タウンポータル", "마을 포털", "城镇传送门", "城鎮傳送門", "พอร์ทัลเมือง"},
    // HintHideFilter (the map's hint bar, with Alt + left click): turn off the Map Key row of the marker clicked
    {"Hide Filter", "Filter ausblenden", "Masquer le filtre", "Nascondi filtro", "Ocultar filtro",
     "Ocultar filtro", "Ukryj filtr", "Скрыть фильтр", "Приховати фільтр", "Filtreyi gizle",
     "フィルターを隠す", "필터 숨기기", "隐藏筛选", "隱藏篩選", "ซ่อนตัวกรอง"},
    // HintUndoFilter (the map's hint bar, Ctrl+Z while there is a filter change or a mark to undo)
    {"Undo", "Rückgängig", "Annuler", "Annulla", "Deshacer", "Desfazer", "Cofnij", "Отменить", "Скасувати", "Geri al",
     "元に戻す", "실행 취소", "撤销", "復原", "เลิกทำ"},
    // HintRedoFilter (the map's hint bar, Ctrl+Y while there is an undone change or mark to redo)
    {"Redo", "Wiederholen", "Rétablir", "Ripeti", "Rehacer", "Refazer", "Ponów", "Вернуть", "Повторити", "Yinele",
     "やり直す", "다시 실행", "重做", "重做", "ทำซ้ำ"},
    // SearchList: the Map Key's search box (under Show All / Hide All); narrows the panel's rows, not the map
    {"Search this list", "Diese Liste durchsuchen", "Rechercher dans cette liste", "Cerca in questo elenco",
     "Buscar en esta lista", "Pesquisar nesta lista", "Szukaj na tej liście", "Поиск по списку", "Пошук у списку",
     "Bu listede ara", "このリストを検索", "이 목록 검색", "搜索此列表", "搜尋此清單", "ค้นหาในรายการนี้"},
    // NoListMatches: the Map Key's search found no row
    {"No matching rows", "Keine passenden Zeilen", "Aucune ligne correspondante", "Nessuna riga corrispondente",
     "Ninguna fila coincide", "Nenhuma linha corresponde", "Brak pasujących wierszy", "Нет подходящих строк",
     "Немає відповідних рядків", "Eşleşen satır yok", "一致する行はありません", "일치하는 항목 없음", "没有匹配的行",
     "沒有符合的列", "ไม่มีแถวที่ตรงกัน"},
    // WoodChest: the World & Resources row and the map's name for the world's wooden loot chests (the game's own
    // "Wooden Chest" text is used while the mod follows the game's language)
    {"Wooden Chest", "Holztruhe", "Coffre en bois", "Forziere di legno", "Cofre de madera", "Baú de madeira",
     "Drewniana skrzynia", "Деревянный сундук", "Дерев'яна скриня", "Ahşap Sandık", "木の宝箱", "나무 상자", "木宝箱",
     "木寶箱", "หีบไม้"},
    // WoodSarcophagus: a wooden loot sarcophagus (crypts, cairns)
    {"Wooden Sarcophagus", "Holzsarkophag", "Sarcophage en bois", "Sarcofago di legno", "Sarcófago de madera",
     "Sarcófago de madeira", "Drewniany sarkofag", "Деревянный саркофаг", "Дерев'яний саркофаг", "Ahşap Lahit",
     "木の石棺", "나무 석관", "木石棺", "木石棺", "โลงศพไม้"},
    // VanillaWorldMap: Settings > Advanced; the World Map as the game draws it without the mod, the minimap stays
    {"Vanilla World Map", "Weltkarte ohne Mod", "Carte du monde d'origine", "Mappa del mondo originale",
     "Mapa del mundo original", "Mapa-múndi original", "Oryginalna mapa świata", "Обычная карта мира",
     "Звичайна карта світу", "Orijinal Dünya Haritası", "ワールドマップを標準に", "기본 월드 맵", "原版世界地图",
     "原版世界地圖", "แผนที่โลกแบบดั้งเดิม"},
    // VanillaMinimap: Settings > Advanced, under Vanilla World Map; the minimap with the game's own markers only
    {"Vanilla Minimap", "Minikarte ohne Mod", "Mini-carte d'origine", "Minimappa originale", "Minimapa original",
     "Minimapa original", "Oryginalna minimapa", "Обычная мини-карта", "Звичайна мінікарта", "Orijinal Mini Harita",
     "ミニマップを標準に", "기본 미니맵", "原版小地图", "原版小地圖", "มินิแมพแบบดั้งเดิม"},
    // DungeonMap: the World Map's button inside a Hollow Hall, back to the hall's own floor plan
    {"Dungeon Map", "Dungeonkarte", "Carte du donjon", "Mappa del dungeon", "Mapa de la mazmorra", "Mapa da masmorra",
     "Mapa lochu", "Карта подземелья", "Карта підземелля", "Zindan Haritası", "ダンジョンマップ", "던전 지도", "地下城地图",
     "地下城地圖", "แผนที่ดันเจี้ยน"},
    // OverworldMap: the World Map's button inside a Hollow Hall, the world above (centred on the hall's entrance)
    {"Overworld Map", "Oberweltkarte", "Carte du monde", "Mappa del mondo", "Mapa del mundo", "Mapa do mundo",
     "Mapa świata", "Карта мира", "Карта світу", "Dünya Haritası", "ワールドマップ", "월드 맵", "世界地图", "世界地圖",
     "แผนที่โลก"},
    // CatGround: the Map Key section of the regional rock and sand (Granite, Basalt, Shell Limestone...) shown as areas
    {"GROUND", "BODEN", "SOL", "TERRENO", "TERRENO", "TERRENO", "GRUNT", "ГРУНТ", "ҐРУНТ", "ZEMİN", "地面", "지면",
     "地面", "地面", "พื้นดิน"},
    // RegionNames: Settings > Advanced, the regions' names (Springlands, Revelwood...) written on the World Map
    {"Region Names", "Regionsnamen", "Noms des régions", "Nomi delle regioni", "Nombres de regiones", "Nomes das regiões",
     "Nazwy regionów", "Названия регионов", "Назви регіонів", "Bölge adları", "地域名", "지역 이름", "区域名称", "區域名稱",
     "ชื่อภูมิภาค"},
    // DungeonSpoils: the chests in a Hollow Hall's end room (Ranger Armor Chest and the like), on the map
    {"Dungeon Spoils Chests", "Verliesbeute", "Butin du donjon", "Bottino del dungeon", "Botín de la mazmorra",
     "Espólios da masmorra", "Łupy z lochu", "Трофеи подземелья", "Трофеї підземелля", "Zindan ganimeti", "ダンジョンの戦利品",
     "던전 전리품", "地下城战利品", "地下城戰利品", "ของรางวัลดันเจี้ยน"},
    // RangerChest / MageChest / WarriorChest: a Hollow Hall's end-room class sarcophagus (the game: Ranger Armor Chest,
    // Ranger Weapon Chest...), on the map's hover
    {"Ranger Chest", "Waldläufer-Truhe", "Coffre de rôdeur", "Forziere del ranger", "Cofre de explorador", "Baú de patrulheiro",
     "Skrzynia tropiciela", "Сундук следопыта", "Скриня слідопита", "Korucu sandığı", "レンジャーの宝箱", "레인저 상자",
     "游侠宝箱", "遊俠寶箱", "หีบเรนเจอร์"},
    {"Mage Chest", "Magier-Truhe", "Coffre de mage", "Forziere del mago", "Cofre de mago", "Baú de mago", "Skrzynia maga",
     "Сундук мага", "Скриня мага", "Büyücü sandığı", "メイジの宝箱", "마법사 상자", "法师宝箱", "法師寶箱", "หีบนักเวท"},
    {"Warrior Chest", "Krieger-Truhe", "Coffre de guerrier", "Forziere del guerriero", "Cofre de guerrero", "Baú de guerreiro",
     "Skrzynia wojownika", "Сундук воина", "Скриня воїна", "Savaşçı sandığı", "戦士の宝箱", "전사 상자", "战士宝箱", "戰士寶箱",
     "หีบนักรบ"},
    // PadOpenKey: under the Map Key while a controller is in use; the View button moves the controller into the panel
    {"View: Map Key", "Ansicht: Legende", "Affichage : légende", "Visualizza: legenda", "Vista: leyenda",
     "Exibir: legenda", "Widok: legenda", "Просмотр: легенда", "Перегляд: легенда", "Görünüm: Lejant",
     "ビュー：凡例", "보기: 범례", "视图：图例", "檢視：圖例", "มุมมอง: คำอธิบาย"},
    // PadKeyNav: the same place while the controller steers the panel
    {"D-pad: Move   A: Select   B: Back", "Steuerkreuz: Bewegen   A: Wählen   B: Zurück",
     "Croix : déplacer   A : choisir   B : retour", "Croce: sposta   A: scegli   B: indietro",
     "Cruceta: mover   A: elegir   B: volver", "Direcional: mover   A: escolher   B: voltar",
     "Krzyżak: ruch   A: wybierz   B: wróć", "Крестовина: выбор   A: нажать   B: назад",
     "Хрестовина: вибір   A: натиснути   B: назад", "Yön tuşları: gez   A: seç   B: geri",
     "十字キー：移動   A：決定   B：戻る", "방향 패드: 이동   A: 선택   B: 뒤로", "方向键：移动   A：选择   B：返回",
     "方向鍵：移動   A：選擇   B：返回", "ปุ่มทิศทาง: เลื่อน   A: เลือก   B: กลับ"},
    // LevelTint: Settings > Advanced, under Level Areas: how strongly the areas' colours cover the map (borders and
    // level badges stay as they are)
    {"Tint Strength", "Farbstärke", "Intensité de la teinte", "Intensità della tinta", "Intensidad del tinte",
     "Intensidade da cor", "Siła zabarwienia", "Сила заливки", "Сила заливки", "Renk yoğunluğu", "色の濃さ", "색 농도",
     "着色强度", "著色強度", "ความเข้มของสี"},
    // Container: Find on the map, an item the game always puts in one container that is not a chest (a crate, a box)
    {"Container", "Behälter", "Conteneur", "Contenitore", "Contenedor", "Recipiente", "Pojemnik", "Контейнер",
     "Контейнер", "Kap", "容器", "보관함", "容器", "容器", "ภาชนะ"},
    // MarkRefilled (the map's message for Ctrl + click): a looted chest marked as filled again
    {"Refilled", "Wieder gefüllt", "Rempli", "Riempito", "Rellenado", "Reabastecido", "Uzupełnione", "Пополнено",
     "Поповнено", "Yeniden dolu", "補充済み", "다시 채워짐", "已重新填充", "已重新填充", "เติมใหม่แล้ว"},
    // MarkRespawned (the map's message for Ctrl + click): a beaten boss marked as back
    {"Respawned", "Wieder da", "Réapparu", "Ricomparso", "Reaparecido", "Reapareceu", "Odrodzony", "Возродился",
     "Відродився", "Yeniden doğdu", "復活済み", "다시 나타남", "已重生", "已重生", "เกิดใหม่แล้ว"},
    // HintTeleport (the map's hint bar, with Embervale Teleport installed): hold this on a spot to teleport there
    {"Teleport (hold)", "Teleport (halten)", "Téléporter (maintenir)", "Teletrasporto (tieni premuto)", "Teletransporte (mantener)",
     "Teleportar (segurar)", "Teleport (przytrzymaj)", "Телепорт (удерживать)", "Телепорт (утримувати)", "Işınlan (basılı tut)",
     "テレポート（長押し）", "순간이동 (길게 누르기)", "传送（长按）", "傳送（長按）", "เทเลพอร์ต (กดค้าง)"},
    // Floor (a vault's or spire's map and minimap: "Floor 2 / 3", the floors the teleporters break it into; the game
    // has no word of its own for one)
    {"Floor", "Etage", "Étage", "Piano", "Piso", "Andar", "Piętro", "Этаж", "Поверх", "Kat", "階", "층", "层", "層", "ชั้น"},
    // TeleportPair (a vault's or spire's map legend): two pads with the same letter take you to each other
    {"Teleporter pair", "Teleporterpaar", "Paire de téléporteurs", "Coppia di teletrasporti", "Par de teletransportadores",
     "Par de teletransportadores", "Para teleporterów", "Пара телепортов", "Пара телепортів", "Işınlayıcı çifti",
     "テレポーターの対", "순간이동기 쌍", "传送器对", "傳送器對", "แท่นเทเลพอร์ตคู่"},
    // OneWayTeleport (the legend): a pad that takes you somewhere with no way back by it (a spire's top, a vault's exit)
    {"One-way teleporter", "Einweg-Teleporter", "Téléporteur à sens unique", "Teletrasporto a senso unico",
     "Teletransportador de un solo sentido", "Teletransportador de mão única", "Teleporter jednokierunkowy",
     "Односторонний телепорт", "Односторонній телепорт", "Tek yönlü ışınlayıcı", "一方通行のテレポーター",
     "일방통행 순간이동기", "单向传送器", "單向傳送器", "แท่นเทเลพอร์ตทางเดียว"},
    // SpikeTrap, FireTrap, ElectricTrap, TrapRail (the legend: a vault's or spire's traps, drawn on its floors)
    {"Spike trap", "Stachelfalle", "Piège à pointes", "Trappola a punte", "Trampa de pinchos", "Armadilha de espinhos",
     "Pułapka z kolcami", "Ловушка с шипами", "Пастка з шипами", "Dikenli tuzak", "トゲの罠", "가시 함정", "尖刺陷阱",
     "尖刺陷阱", "กับดักหนาม"},
    {"Fireball trap", "Feuerballfalle", "Piège à boules de feu", "Trappola a palle di fuoco", "Trampa de bolas de fuego",
     "Armadilha de bolas de fogo", "Pułapka z kulami ognia", "Ловушка с огненными шарами", "Пастка з вогняними кулями",
     "Ateş topu tuzağı", "火の玉の罠", "화염구 함정", "火球陷阱", "火球陷阱", "กับดักลูกไฟ"},
    {"Electric trap", "Elektrofalle", "Piège électrique", "Trappola elettrica", "Trampa eléctrica", "Armadilha elétrica",
     "Pułapka elektryczna", "Электрическая ловушка", "Електрична пастка", "Elektrik tuzağı", "電撃の罠", "전기 함정",
     "电击陷阱", "電擊陷阱", "กับดักไฟฟ้า"},
    {"Trap rail", "Fallenschiene", "Rail de piège", "Binario della trappola", "Riel de trampa", "Trilho de armadilha",
     "Szyna pułapki", "Рельс ловушки", "Рейка пастки", "Tuzak rayı", "罠のレール", "함정 레일", "陷阱轨道", "陷阱軌道",
     "รางกับดัก"},
    // LockedDoor, ClosedDoor, OpenDoor (the legend: a door's live state; a locked one waits for a switch)
    {"Locked door", "Verschlossene Tür", "Porte verrouillée", "Porta chiusa a chiave", "Puerta cerrada con llave",
     "Porta trancada", "Zamknięte drzwi", "Запертая дверь", "Замкнені двері", "Kilitli kapı", "施錠された扉", "잠긴 문",
     "锁住的门", "鎖住的門", "ประตูที่ล็อก"},
    {"Closed door", "Geschlossene Tür", "Porte fermée", "Porta chiusa", "Puerta cerrada", "Porta fechada", "Drzwi do otwarcia",
     "Закрытая дверь", "Зачинені двері", "Kapalı kapı", "閉じた扉", "닫힌 문", "关闭的门", "關閉的門", "ประตูที่ปิด"},
    {"Unlocked door", "Entriegelte Tür", "Porte déverrouillée", "Porta sbloccata", "Puerta desbloqueada", "Porta destrancada",
     "Odblokowane drzwi", "Отпертая дверь", "Відімкнені двері", "Kilidi açık kapı", "解錠された扉", "잠금 해제된 문",
     "已解锁的门", "已解鎖的門", "ประตูที่ปลดล็อก"},
    // PressurePlate, ButtonLever, ShootSwitch (the legend: the three kinds of switch: stand on it, press it, shoot it)
    {"Pressure plate", "Druckplatte", "Plaque de pression", "Piastra a pressione", "Placa de presión", "Placa de pressão",
     "Płyta naciskowa", "Нажимная плита", "Натискна плита", "Basınç plakası", "感圧板", "압력판", "压力板", "壓力板",
     "แผ่นกดเหยียบ"},
    {"Button or lever", "Knopf oder Hebel", "Bouton ou levier", "Pulsante o leva", "Botón o palanca", "Botão ou alavanca",
     "Przycisk lub dźwignia", "Кнопка или рычаг", "Кнопка або важіль", "Düğme veya kol", "ボタン／レバー", "버튼 또는 레버",
     "按钮或拉杆", "按鈕或拉桿", "ปุ่มหรือคันโยก"},
    {"Shootable switch", "Schießschalter", "Interrupteur à tirer", "Interruttore da colpire", "Interruptor de disparo",
     "Interruptor de tiro", "Przełącznik do strzelania", "Переключатель-мишень", "Перемикач-мішень", "Vurulabilir anahtar",
     "射撃スイッチ", "사격 스위치", "射击开关", "射擊開關", "สวิตช์ยิง"},
    // MagicBarrier (the legend)
    {"Magic barrier", "Magische Barriere", "Barrière magique", "Barriera magica", "Barrera mágica", "Barreira mágica",
     "Magiczna bariera", "Магический барьер", "Магічний бар'єр", "Büyülü bariyer", "魔法の障壁", "마법 장벽", "魔法屏障",
     "魔法屏障", "กำแพงเวทมนตร์"},
    // Presets (the Map Key's preset strip, when no slot is hovered or matches): saved sets of filters
    {"Presets", "Voreinstellungen", "Préréglages", "Preimpostazioni", "Ajustes", "Predefinições", "Ustawienia", "Наборы",
     "Набори", "Ön ayarlar", "プリセット", "프리셋", "预设", "預設", "พรีเซ็ต"},
    // PresetChests, PresetMining, PresetExploring, PresetBosses, PresetPlants: the five built-in presets' names
    {"Chests", "Truhen", "Coffres", "Forzieri", "Cofres", "Baús", "Skrzynie", "Сундуки", "Скрині", "Sandıklar", "宝箱",
     "상자", "宝箱", "寶箱", "หีบ"},
    {"Mining & materials", "Bergbau & Materialien", "Minage et matériaux", "Estrazione e materiali", "Minería y materiales",
     "Mineração e materiais", "Górnictwo i materiały", "Добыча и материалы", "Видобуток і матеріали",
     "Madencilik ve malzemeler", "採掘と素材", "채광과 재료", "采矿与材料", "採礦與材料", "การขุดและวัตถุดิบ"},
    {"Exploring", "Erkunden", "Exploration", "Esplorazione", "Exploración", "Exploração", "Eksploracja", "Исследование",
     "Дослідження", "Keşif", "探索", "탐험", "探索", "探索", "สำรวจ"},
    {"Bosses & creatures", "Bosse & Kreaturen", "Boss et créatures", "Boss e creature", "Jefes y criaturas",
     "Chefes e criaturas", "Bossowie i stwory", "Боссы и существа", "Боси та істоти", "Patronlar ve yaratıklar",
     "ボスと生き物", "보스와 생물", "首领与生物", "首領與生物", "บอสและสัตว์"},
    {"Plants & bait", "Pflanzen & Köder", "Plantes et appâts", "Piante ed esche", "Plantas y cebos", "Plantas e iscas",
     "Rośliny i przynęty", "Растения и приманки", "Рослини та принади", "Bitkiler ve yemler", "植物とエサ", "식물과 미끼",
     "植物与鱼饵", "植物與魚餌", "พืชและเหยื่อ"},
    // PresetTip (hovering a preset slot): a preset holds the filters and the World Map's settings (fog, regions, ...)
    {"Click: apply.\nCtrl + click: save the current filters and map settings into it.\nRight click: rename.",
     "Klick: anwenden.\nStrg + Klick: aktuelle Filter und Karteneinstellungen hier speichern.\nRechtsklick: umbenennen.",
     "Clic : appliquer.\nCtrl + clic : y enregistrer les filtres et réglages de carte actuels.\nClic droit : renommer.",
     "Clic: applica.\nCtrl + clic: salva qui i filtri e le impostazioni della mappa attuali.\nClic destro: rinomina.",
     "Clic: aplicar.\nCtrl + clic: guardar aquí los filtros y ajustes del mapa actuales.\nClic derecho: renombrar.",
     "Clique: aplicar.\nCtrl + clique: salvar aqui os filtros e as configurações do mapa atuais.\nClique direito: renomear.",
     "Klik: zastosuj.\nCtrl + klik: zapisz tu obecne filtry i ustawienia mapy.\nPrawy klik: zmień nazwę.",
     "Щелчок: применить.\nCtrl + щелчок: сохранить сюда текущие фильтры и настройки карты.\nПравый щелчок: переименовать.",
     "Клік: застосувати.\nCtrl + клік: зберегти сюди поточні фільтри й налаштування мапи.\nПравий клік: перейменувати.",
     "Tıkla: uygula.\nCtrl + tıkla: mevcut filtreleri ve harita ayarlarını buraya kaydet.\nSağ tık: yeniden adlandır.",
     "クリック: 適用。\nCtrl + クリック: 今のフィルターとマップ設定をここに保存。\n右クリック: 名前を変更。",
     "클릭: 적용.\nCtrl + 클릭: 지금 필터와 지도 설정을 여기에 저장.\n우클릭: 이름 변경.",
     "单击：应用。\nCtrl + 单击：把当前筛选和地图设置保存到这里。\n右键：重命名。",
     "點擊：套用。\nCtrl + 點擊：把目前篩選和地圖設定儲存到這裡。\n右鍵：重新命名。",
     "คลิก: ใช้\nCtrl + คลิก: บันทึกตัวกรองและการตั้งค่าแผนที่ปัจจุบันไว้ที่นี่\nคลิกขวา: เปลี่ยนชื่อ"},
    // PresetApplied, PresetSaved (the map's message; %s is the preset's name)
    {"Preset applied: %s", "Voreinstellung angewendet: %s", "Préréglage appliqué : %s", "Preimpostazione applicata: %s",
     "Ajuste aplicado: %s", "Predefinição aplicada: %s", "Zastosowano ustawienie: %s", "Набор применён: %s",
     "Набір застосовано: %s", "Ön ayar uygulandı: %s", "プリセットを適用: %s", "프리셋 적용: %s", "已应用预设：%s",
     "已套用預設：%s", "ใช้พรีเซ็ตแล้ว: %s"},
    {"Preset saved: %s", "Voreinstellung gespeichert: %s", "Préréglage enregistré : %s", "Preimpostazione salvata: %s",
     "Ajuste guardado: %s", "Predefinição salva: %s", "Zapisano ustawienie: %s", "Набор сохранён: %s",
     "Набір збережено: %s", "Ön ayar kaydedildi: %s", "プリセットを保存: %s", "프리셋 저장: %s", "已保存预设：%s",
     "已儲存預設：%s", "บันทึกพรีเซ็ตแล้ว: %s"},
    // PresetRenameHint (while a preset's name is typed)
    {"Type a name. Enter keeps it, Esc cancels.", "Namen eingeben. Enter übernimmt, Esc bricht ab.",
     "Tapez un nom. Entrée valide, Échap annule.", "Scrivi un nome. Invio conferma, Esc annulla.",
     "Escribe un nombre. Intro lo guarda, Esc cancela.", "Digite um nome. Enter confirma, Esc cancela.",
     "Wpisz nazwę. Enter zatwierdza, Esc anuluje.", "Введите название. Enter сохраняет, Esc отменяет.",
     "Введіть назву. Enter зберігає, Esc скасовує.", "Bir ad yazın. Enter kaydeder, Esc iptal eder.",
     "名前を入力。Enterで決定、Escで取り消し。", "이름을 입력하세요. Enter는 저장, Esc는 취소.",
     "输入名称。Enter 确认，Esc 取消。", "輸入名稱。Enter 確認，Esc 取消。", "พิมพ์ชื่อ Enter เพื่อบันทึก Esc เพื่อยกเลิก"},
    // PlaceDone (a place marked done by hand with Ctrl + click: "Night Sanctum - Done: ON")
    {"Done", "Erledigt", "Terminé", "Completato", "Hecho", "Concluído", "Zrobione", "Готово", "Готово", "Tamamlandı",
     "完了", "완료", "完成", "完成", "เสร็จแล้ว"},
    // DungeonMaps (Settings: the Hollow Halls', vaults' and spires' own maps on the World Map and minimap)
    {"Dungeon Maps", "Dungeon-Karten", "Cartes des donjons", "Mappe dei dungeon", "Mapas de mazmorras", "Mapas de masmorras",
     "Mapy lochów", "Карты подземелий", "Карти підземель", "Zindan haritaları", "ダンジョンマップ", "던전 지도", "地下城地图",
     "地下城地圖", "แผนที่ดันเจี้ยน"},
    // CantMark (Ctrl + click on a marker that can't be marked: a quest, an Elixir Well the game checks off, an ore)
    {"Can't be marked", "Nicht markierbar", "Ne peut pas être marqué", "Non contrassegnabile", "No se puede marcar",
     "Não pode ser marcado", "Nie można oznaczyć", "Нельзя отметить", "Не можна позначити", "İşaretlenemez",
     "マークできません", "표시할 수 없음", "无法标记", "無法標記", "ทำเครื่องหมายไม่ได้"},
    // MapDesk (Settings: the World Map lies on a cartographer's desk that pans and zooms with it)
    {"Map Desk", "Kartentisch", "Table de carte", "Tavolo delle mappe", "Mesa de mapas", "Mesa de mapas", "Stół z mapą",
     "Стол с картой", "Стіл з мапою", "Harita masası", "マップ机", "지도 책상", "地图桌", "地圖桌", "โต๊ะแผนที่"},
    // NearbyCreatures (Settings: the creature rows show the live creatures near you on the minimap, not their spawn points)
    {"Nearby Creatures Only", "Nur Kreaturen in der Nähe", "Créatures proches seulement", "Solo creature vicine",
     "Solo criaturas cercanas", "Só criaturas próximas", "Tylko pobliskie stworzenia", "Только существа рядом",
     "Лише істоти поруч", "Yalnızca yakındaki yaratıklar", "近くの生き物のみ", "근처 생물만", "仅附近生物", "僅附近生物",
     "เฉพาะสิ่งมีชีวิตใกล้ตัว"},
    // SecMap / SecMinimap / SecLook / SecFilters: the settings card's section headers (the World Map's settings, the
    // minimap's, how the maps look, the Map Key's filters)
    {"WORLD MAP", "WELTKARTE", "CARTE DU MONDE", "MAPPA DEL MONDO", "MAPA DEL MUNDO", "MAPA-MÚNDI", "MAPA ŚWIATA",
     "КАРТА МИРА", "МАПА СВІТУ", "DÜNYA HARİTASI", "ワールドマップ", "월드 맵", "世界地图", "世界地圖", "แผนที่โลก"},
    {"MINIMAP", "MINIKARTE", "MINI-CARTE", "MINIMAPPA", "MINIMAPA", "MINIMAPA", "MINIMAPA", "МИНИ-КАРТА", "МІНІМАПА",
     "MİNİ HARİTA", "ミニマップ", "미니맵", "小地图", "小地圖", "แผนที่ย่อ"},
    {"LOOK", "AUSSEHEN", "APPARENCE", "ASPETTO", "APARIENCIA", "APARÊNCIA", "WYGLĄD", "ВНЕШНИЙ ВИД", "ВИГЛЯД",
     "GÖRÜNÜM", "外観", "외형", "外观", "外觀", "รูปลักษณ์"},
    {"FILTERS", "FILTER", "FILTRES", "FILTRI", "FILTROS", "FILTROS", "FILTRY", "ФИЛЬТРЫ", "ФІЛЬТРИ", "FİLTRELER",
     "フィルター", "필터", "筛选", "篩選", "ตัวกรอง"},
    // HideOnWorldMap: Settings, under Nearby Creatures Only: the creature rows' spawn points off the World Map too
    {"Hide on World Map", "Auf Weltkarte ausblenden", "Masquer sur la carte du monde", "Nascondi sulla mappa del mondo",
     "Ocultar en el mapa del mundo", "Ocultar no mapa-múndi", "Ukryj na mapie świata", "Скрыть на карте мира",
     "Сховати на мапі світу", "Dünya haritasında gizle", "ワールドマップで隠す", "월드 맵에서 숨기기", "在世界地图上隐藏",
     "在世界地圖上隱藏", "ซ่อนบนแผนที่โลก"},
    // ExactMatch: the Find box's checkbox, only names holding the whole text (Find's own wording)
    {"Exact match", "Genaue Suche", "Correspondance exacte", "Corrispondenza esatta", "Coincidencia exacta",
     "Correspondência exata", "Dokładne dopasowanie", "Точное совпадение", "Точний збіг", "Tam eşleşme", "完全一致",
     "정확히 일치", "精确匹配", "精確比對", "ตรงทั้งหมด"},
    // ExactHiddenFmt (%d): Exact match left nothing; how many it hides (the number last: no plural forms)
    {"Exact match hides %d results.", "Genaue Suche blendet Treffer aus: %d", "Résultats masqués par la correspondance exacte : %d",
     "Risultati nascosti dalla corrispondenza esatta: %d", "Resultados ocultos por la coincidencia exacta: %d",
     "Resultados ocultos pela correspondência exata: %d", "Ukryte przez dokładne dopasowanie: %d",
     "Скрыто точным совпадением: %d", "Приховано точним збігом: %d", "Tam eşleşmenin gizlediği sonuçlar: %d",
     "完全一致で非表示: %d件", "정확히 일치로 숨김: %d개", "精确匹配隐藏的结果: %d", "精確比對隱藏的結果: %d",
     "ผลลัพธ์ที่ซ่อนโดยการตรงทั้งหมด: %d"},
    // NearbyCreaturesTip: Nearby Creatures Only switched on with every creature row off
    {"Nearby Creatures Only shows the creatures whose rows are on under CREATURES in the Map Key. They are all off now: turn on the creatures you want to see.",
     "Nur Kreaturen in der Nähe zeigt die Kreaturen, deren Zeilen unter KREATUREN in der Kartenlegende an sind. Gerade sind alle aus: Schalte die Kreaturen ein, die du sehen willst.",
     "Créatures proches seulement montre les créatures dont les lignes sont activées sous CRÉATURES dans la légende. Elles sont toutes désactivées : activez celles que vous voulez voir.",
     "Solo creature vicine mostra le creature le cui righe sono attive sotto CREATURE nella legenda. Ora sono tutte spente: attiva quelle che vuoi vedere.",
     "Solo criaturas cercanas muestra las criaturas cuyas filas están activadas en CRIATURAS de la leyenda. Ahora están todas desactivadas: activa las que quieras ver.",
     "Só criaturas próximas mostra as criaturas cujas linhas estão ligadas em CRIATURAS na legenda. Agora estão todas desligadas: ligue as que quiser ver.",
     "Tylko pobliskie stworzenia pokazuje stworzenia, których wiersze są włączone w sekcji STWORZENIA legendy. Teraz wszystkie są wyłączone: włącz te, które chcesz widzieć.",
     "«Только существа рядом» показывает существ, чьи строки включены в разделе СУЩЕСТВА легенды. Сейчас все выключены: включите тех, кого хотите видеть.",
     "«Лише істоти поруч» показує істот, чиї рядки увімкнені в розділі ІСТОТИ легенди. Зараз усі вимкнені: увімкніть тих, кого хочете бачити.",
     "Yalnızca yakındaki yaratıklar, lejantta YARATIKLAR altında satırı açık olan yaratıkları gösterir. Şu an hepsi kapalı: görmek istediklerini aç.",
     "「近くの生き物のみ」は、凡例の「生き物」で行がオンの生き物だけを表示します。今はすべてオフです。見たい生き物をオンにしてください。",
     "근처 생물만은 지도 범례의 생물 항목에서 켜진 줄의 생물만 표시합니다. 지금은 모두 꺼져 있습니다. 보고 싶은 생물을 켜세요.",
     "“仅附近生物”只显示地图图例“生物”中已开启的生物。现在全部关闭：请开启想看到的生物。",
     "「僅附近生物」只顯示地圖圖例「生物」中已開啟的生物。現在全部關閉：請開啟想看到的生物。",
     "เฉพาะสิ่งมีชีวิตใกล้ตัว จะแสดงเฉพาะสิ่งมีชีวิตที่เปิดแถวไว้ในหมวดสิ่งมีชีวิตของคำอธิบายแผนที่ ตอนนี้ปิดอยู่ทั้งหมด เปิดตัวที่คุณอยากเห็น"},
    // Ok
    {"OK", "OK", "OK", "OK", "Aceptar", "OK", "OK", "ОК", "ОК", "Tamam", "OK", "확인", "确定", "確定", "ตกลง"},
    // DontShowAgain
    {"Don't show again", "Nicht mehr anzeigen", "Ne plus afficher", "Non mostrare più", "No volver a mostrar", "Não mostrar novamente",
     "Nie pokazuj ponownie", "Больше не показывать", "Більше не показувати", "Bir daha gösterme", "今後表示しない", "다시 표시 안 함",
     "不再显示", "不再顯示", "ไม่ต้องแสดงอีก"},
    // NearbyCreaturesTrackedFmt (%s: the creature rows on, a few by name then +N)
    {"Nearby Creatures Only shows the creatures whose rows are on under CREATURES in the Map Key. Shown now: %s.",
     "Nur Kreaturen in der Nähe zeigt die Kreaturen, deren Zeilen unter KREATUREN in der Kartenlegende an sind. Jetzt gezeigt: %s.",
     "Créatures proches seulement montre les créatures dont les lignes sont activées sous CRÉATURES dans la légende. Affichées : %s.",
     "Solo creature vicine mostra le creature le cui righe sono attive sotto CREATURE nella legenda. Mostrate ora: %s.",
     "Solo criaturas cercanas muestra las criaturas cuyas filas están activadas en CRIATURAS de la leyenda. Se muestran: %s.",
     "Só criaturas próximas mostra as criaturas cujas linhas estão ligadas em CRIATURAS na legenda. Mostradas agora: %s.",
     "Tylko pobliskie stworzenia pokazuje stworzenia, których wiersze są włączone w sekcji STWORZENIA legendy. Teraz widoczne: %s.",
     "«Только существа рядом» показывает существ, чьи строки включены в разделе СУЩЕСТВА легенды. Сейчас видны: %s.",
     "«Лише істоти поруч» показує істот, чиї рядки увімкнені в розділі ІСТОТИ легенди. Зараз видно: %s.",
     "Yalnızca yakındaki yaratıklar, lejantta YARATIKLAR altında satırı açık olan yaratıkları gösterir. Şu an gösterilen: %s.",
     "「近くの生き物のみ」は、凡例の「生き物」で行がオンの生き物だけを表示します。表示中: %s",
     "근처 생물만은 지도 범례의 생물 항목에서 켜진 줄의 생물만 표시합니다. 지금 표시: %s.",
     "“仅附近生物”只显示地图图例“生物”中已开启的生物。当前显示：%s。",
     "「僅附近生物」只顯示地圖圖例「生物」中已開啟的生物。目前顯示：%s。",
     "เฉพาะสิ่งมีชีวิตใกล้ตัว จะแสดงเฉพาะสิ่งมีชีวิตที่เปิดแถวไว้ในหมวดสิ่งมีชีวิตของคำอธิบายแผนที่ ตอนนี้แสดง: %s"},
    // SpreadPins: Settings, a card listing the pins on top of each other under the cursor
    {"Stacked Pins List", "Liste gestapelter Pins", "Liste des épingles empilées", "Elenco segnalini sovrapposti",
     "Lista de marcadores apilados", "Lista de marcadores empilhados", "Lista nałożonych znaczników", "Список наложенных меток",
     "Список накладених міток", "Üst üste işaret listesi", "重なったピンの一覧", "겹친 핀 목록", "重叠图钉列表", "重疊圖釘列表",
     "รายการหมุดที่ซ้อนกัน"},
    // HoverPanels: Settings, the dark panel behind a name shown when hovering a pin on the World Map (off: the text alone)
    {"Hover Name Backgrounds", "Hintergrund der Namen beim Zeigen", "Fond des noms au survol", "Sfondo dei nomi al passaggio",
     "Fondo de los nombres al pasar", "Fundo dos nomes ao passar", "Tło nazw po najechaniu", "Фон названий при наведении",
     "Тло назв під час наведення", "Üzerine gelince ad arka planı", "ホバー時の名前の背景", "마우스 오버 이름 배경",
     "悬停名称背景", "懸停名稱背景", "พื้นหลังชื่อเมื่อชี้"},
    // MinimapOpacity: Settings > Minimap, how see-through the minimap and its info bar are (20 to 100 %)
    {"Minimap Opacity", "Deckkraft der Minikarte", "Opacité de la mini-carte", "Opacità della minimappa",
     "Opacidad del minimapa", "Opacidade do minimapa", "Krycie minimapy", "Непрозрачность миникарты",
     "Непрозорість мінікарти", "Mini harita opaklığı", "ミニマップの不透明度", "미니맵 불투명도", "小地图不透明度",
     "小地圖不透明度", "ความทึบของแผนที่ย่อ"},
    // CameraUp: Settings > Minimap Rotation, the minimap turned so the way the camera looks is up (Ykses)
    {"Camera Up", "Kamera oben", "Caméra en haut", "Camera in alto", "Cámara arriba", "Câmera acima", "Kamera u góry",
     "По камере", "За камерою", "Kamera yukarı", "カメラが上", "카메라 위", "镜头朝上", "鏡頭朝上", "กล้องขึ้น"},
    // ChestsOnWorldMap: Settings > World Map, the chests on the World Map (Hide: the minimap and G G only; TheAzathos)
    {"Chests on World Map", "Truhen auf der Weltkarte", "Coffres sur la carte du monde", "Forzieri sulla mappa del mondo",
     "Cofres en el mapa del mundo", "Baús no mapa-múndi", "Skrzynie na mapie świata", "Сундуки на карте мира",
     "Скрині на карті світу", "Dünya haritasında sandıklar", "ワールドマップの宝箱", "월드맵의 상자", "世界地图上的宝箱",
     "世界地圖上的寶箱", "หีบบนแผนที่โลก"},
    // FogReveal: Settings > World Map, how far round you the map's fog clears as you go (100 % the game's; izisot)
    {"Fog Reveal Radius", "Aufdeckradius des Nebels", "Rayon de révélation du brouillard", "Raggio di rivelazione della nebbia",
     "Radio de revelación de la niebla", "Raio de revelação da névoa", "Promień odkrywania mgły", "Радиус открытия тумана",
     "Радіус відкриття туману", "Sis açma yarıçapı", "霧が晴れる半径", "안개 걷힘 반경", "迷雾揭示半径", "迷霧揭示半徑",
     "รัศมีการเปิดหมอก"},
    // SharedPins: Settings > World Map, custom pins you place shown to the other players with the mod (and theirs to you)
    {"Share Custom Pins", "Eigene Markierungen teilen", "Partager les repères perso", "Condividi segnalini personali",
     "Compartir marcadores propios", "Compartilhar marcadores próprios", "Udostępniaj własne znaczniki", "Делиться своими метками",
     "Ділитися власними мітками", "Özel işaretleri paylaş", "カスタムピンを共有", "사용자 핀 공유", "共享自定义标记", "共享自訂標記",
     "แชร์หมุดที่กำหนดเอง"},
    // ChestsOnDungeonMaps: Settings > World Map, the chests on a dungeon's own map (Show by default)
    {"Chests on Dungeon Maps", "Truhen auf Dungeon-Karten", "Coffres sur les cartes des donjons", "Forzieri sulle mappe dei dungeon",
     "Cofres en los mapas de mazmorras", "Baús nos mapas de masmorras", "Skrzynie na mapach lochów", "Сундуки на картах подземелий",
     "Скрині на картах підземель", "Zindan haritalarında sandıklar", "ダンジョンマップの宝箱", "던전 지도의 상자", "地下城地图上的宝箱",
     "地下城地圖上的寶箱", "หีบบนแผนที่ดันเจี้ยน"},
    // Teleporter: a vault's teleport pad by its pair's letter ("Teleporter A"), Embervale Teleport's notice names it
    {"Teleporter", "Teleporter", "Téléporteur", "Teletrasporto", "Teletransportador", "Teletransportador", "Teleporter",
     "Телепорт", "Телепорт", "Işınlayıcı", "テレポーター", "순간이동기", "传送器", "傳送器", "แท่นเทเลพอร์ต"},
    // ResetView: the 3D dungeon map's button that puts its turn, tilt and zoom back as they start
    {"Reset View", "Ansicht zurücksetzen", "Réinitialiser la vue", "Reimposta vista", "Restablecer vista", "Redefinir vista",
     "Resetuj widok", "Сбросить вид", "Скинути вигляд", "Görünümü sıfırla", "視点をリセット", "시점 초기화", "重置视角", "重設視角",
     "รีเซ็ตมุมมอง"},
    // RegionDungeonFmt: an Ancient Vault's subtitle on its map, by the region it lies under ("Springlands Dungeon",
    // as the game names its entrance tower "Springlands Dungeon Entrance"); %s the region's name
    {"%s Dungeon", "Dungeon: %s", "Donjon : %s", "Dungeon: %s", "Mazmorra: %s", "Masmorra: %s", "Loch: %s", "Подземелье: %s",
     "Підземелля: %s", "Zindan: %s", "%sのダンジョン", "%s 던전", "%s地下城", "%s地下城", "ดันเจี้ยน: %s"},
    // LiveView: the live view's name (the game itself seen from far above, with the map's pins; its line of help
    // across the top of the screen starts with it)
    {"Live View", "Live-Ansicht", "Vue en direct", "Vista dal vivo", "Vista en vivo", "Visão ao vivo", "Widok na żywo", "Живой вид",
     "Живий вигляд", "Canlı görünüm", "ライブビュー", "라이브 뷰", "实时视图", "即時檢視", "มุมมองสด"},
    // LiveHintMouse: the live view's mouse, in its line of help
    {"Drag: move   Wheel: zoom   Right drag: turn", "Ziehen: bewegen   Mausrad: zoomen   Rechts ziehen: drehen",
     "Glisser : déplacer   Molette : zoom   Glisser droit : tourner", "Trascina: sposta   Rotellina: zoom   Trascina col destro: ruota",
     "Arrastrar: mover   Rueda: zoom   Arrastrar con el botón derecho: girar", "Arrastar: mover   Roda: zoom   Arrastar com o botão direito: girar",
     "Przeciągnij: przesuń   Kółko: zoom   Prawy przycisk: obrót", "Перетаскивание: сдвиг   Колесо: масштаб   Правая кнопка: поворот",
     "Перетягування: зсув   Коліщатко: масштаб   Права кнопка: поворот", "Sürükle: kaydır   Tekerlek: yakınlaştır   Sağ tuşla sürükle: döndür",
     "ドラッグ: 移動   ホイール: ズーム   右ドラッグ: 回転", "드래그: 이동   휠: 확대/축소   우클릭 드래그: 회전", "拖动：移动   滚轮：缩放   右键拖动：旋转",
     "拖曳：移動   滾輪：縮放   右鍵拖曳：旋轉", "ลาก: เลื่อน   ล้อเมาส์: ซูม   ลากคลิกขวา: หมุน"},
    // LiveBackToYou: the key that brings the live view back over your character ("Home: Back to you")
    {"Back to you", "Zurück zu dir", "Retour sur vous", "Torna su di te", "Volver a ti", "Voltar para você", "Wróć do siebie", "К себе",
     "До себе", "Sana dön", "自分に戻る", "내 위치로", "回到自己", "回到自己", "กลับมาที่คุณ"},
    // LiveSeeInside: the key that cuts away what stands between the camera and you ("End: See inside")
    {"See inside", "Hineinsehen", "Voir à l'intérieur", "Guarda dentro", "Ver el interior", "Ver por dentro", "Zajrzyj do środka", "Вид внутрь",
     "Вигляд усередину", "İçini gör", "内部を見る", "내부 보기", "查看内部", "查看內部", "มองเข้าไปข้างใน"},
    // LiveFocus: the key that brings the live view to the pin or the spot under the pointer, on its floor ("F: Focus here")
    {"Focus here", "Hierher zentrieren", "Centrer ici", "Centra qui", "Centrar aquí", "Centralizar aqui", "Wyśrodkuj tutaj", "Центр здесь",
     "Центр тут", "Buraya odaklan", "ここを中心に", "여기로 이동", "聚焦此处", "聚焦此處", "โฟกัสที่นี่"},
    // SetWaypoint, ClearWaypoint, SendPing: the live view's click menu, in the game's own words (its loca ids
    // 0xe4622d96, 0x2988d678 and 0x7dfa3521, read from every language's table 2026-11-27)
    {"Set Waypoint", "Wegpunkt setzen", "Définir pt. de repère", "Imposta tappa", "Establecer punto de ruta", "Ponto de Rota",
     "Ustaw punkt trasy", "Установить путевую точку", "Встановити точку маршруту", "Geçiş Noktası olarak belirle", "中間地点指定",
     "중간 지점 설정", "设置路径点", "設定航點", "กำหนดเป้าหมาย"},
    {"Clear Waypoint", "Wegpunkt löschen", "Effacer pt. de repère", "Cancella tappa", "Eliminar punto de ruta", "Retirar Ponto de Rota",
     "Usuń punkt trasy", "Убрать путевую точку", "Зняти точку маршруту", "Geçiş Noktasını kaldır", "中間地点をリセット", "중간 지점 삭제",
     "清除路径点", "清除航點", "ล้างจุดอ้างอิง"},
    {"Send Ping", "Ping senden", "Envoyer un ping", "Invia Ping", "Enviar ubicación", "Enviar Localização", "Wyślij sygnał",
     "Отправить метку", "Відправити мітку", "İşaret Gönder", "場所を発信", "핑 보내기", "发送标记", "傳送標記位置", "ส่งสัญญาณ"},
    // PlayerArrow: Settings > Minimap, which way your own arrow points on the minimap and the dungeon maps (Offshade)
    {"Player Arrow", "Spielerpfeil", "Flèche du joueur", "Freccia del giocatore", "Flecha del jugador", "Seta do jogador",
     "Strzałka gracza", "Стрелка игрока", "Стрілка гравця", "Oyuncu oku", "プレイヤーの矢印", "플레이어 화살표", "玩家箭头",
     "玩家箭頭", "ลูกศรผู้เล่น"},
    // ArrowCharacter: Player Arrow's first choice, the way the character faces
    {"Character", "Charakter", "Personnage", "Personaggio", "Personaje", "Personagem", "Postać", "Персонаж", "Персонаж",
     "Karakter", "キャラクター", "캐릭터", "角色", "角色", "ตัวละคร"},
    // ArrowCamera: Player Arrow's second choice, the way the camera looks (the word as in CameraUp)
    {"Camera", "Kamera", "Caméra", "Camera", "Cámara", "Câmera", "Kamera", "Камера", "Камера", "Kamera", "カメラ", "카메라",
     "镜头", "鏡頭", "กล้อง"},
    // LevelNumbers: Settings > World Map, under Level Areas: the level badges on the areas (off: tint and borders only)
    {"Level Numbers", "Levelzahlen", "Numéros de niveau", "Numeri di livello", "Números de nivel", "Números de nível",
     "Numery poziomów", "Номера уровней", "Номери рівнів", "Seviye sayıları", "レベルの数字", "레벨 숫자", "等级数字",
     "等級數字", "ตัวเลขเลเวล"},
    {"Dotted Borders", "Gepunktete Grenzen", "Frontières en pointillés", "Bordi puntinati", "Bordes punteados", "Bordas pontilhadas",
     "Kropkowane granice", "Точечные границы", "Крапкові межі", "Noktalı sınırlar", "点線の境界", "점선 경계", "点状边界",
     "點狀邊界", "เส้นขอบแบบจุด"},
    // HdMap: Settings > World Map: the photo-like HD map (top-down pictures of the world) on the World Map and minimap
    {"HD Map", "HD-Karte", "Carte HD", "Mappa HD", "Mapa HD", "Mapa HD", "Mapa HD", "HD-карта", "HD-карта", "HD Harita",
     "HDマップ", "HD 지도", "高清地图", "高清地圖", "แผนที่ HD"},
    // HdMapGet: the notice when the greyed HD Map row is clicked without the HD Map add-on installed; [OpenPage] [Cancel]
    {"The HD Map is a separate download and is not installed. Open its Nexus Mods page?",
     "Die HD-Karte ist ein separater Download und nicht installiert. Ihre Nexus-Mods-Seite öffnen?",
     "La carte HD est un téléchargement séparé et n'est pas installée. Ouvrir sa page Nexus Mods ?",
     "La mappa HD è un download separato e non è installata. Aprire la sua pagina su Nexus Mods?",
     "El mapa HD es una descarga aparte y no está instalado. ¿Abrir su página de Nexus Mods?",
     "O mapa HD é um download separado e não está instalado. Abrir a página dele no Nexus Mods?",
     "Mapa HD to osobne pobranie i nie jest zainstalowana. Otworzyć jej stronę w Nexus Mods?",
     "HD-карта скачивается отдельно и не установлена. Открыть её страницу на Nexus Mods?",
     "HD-карта завантажується окремо й не встановлена. Відкрити її сторінку на Nexus Mods?",
     "HD Harita ayrı bir indirmedir ve yüklü değil. Nexus Mods sayfası açılsın mı?",
     "HDマップは別ダウンロードで、インストールされていません。Nexus Modsのページを開きますか?",
     "HD 지도는 별도 다운로드이며 설치되어 있지 않습니다. Nexus Mods 페이지를 열까요?",
     "高清地图需要单独下载,目前尚未安装。要打开它的 Nexus Mods 页面吗?",
     "高清地圖需要另外下載,目前尚未安裝。要開啟它的 Nexus Mods 頁面嗎?",
     "แผนที่ HD เป็นไฟล์ดาวน์โหลดแยกและยังไม่ได้ติดตั้ง เปิดหน้า Nexus Mods ของมันไหม"},
    // OpenPage: the notice's button that opens the web page in the browser
    {"Open Page", "Seite öffnen", "Ouvrir la page", "Apri pagina", "Abrir página", "Abrir página", "Otwórz stronę",
     "Открыть страницу", "Відкрити сторінку", "Sayfayı aç", "ページを開く", "페이지 열기", "打开页面", "開啟頁面", "เปิดหน้า"},
    // MapShroud: Settings > World Map, under HD Map: how much Shroud the HD map and minimap show (0 to 100 %; the same
    // value as Deshrouded's "Shroud on the map" while Deshrouded is on; IsaacOscar). The game's word for the Shroud, as
    // Deshrouded's strings.h
    {"Shroud on the Map", "Miasma auf der Karte", "Brume sur la carte", "Manto sulla mappa", "Velo en el mapa",
     "Mortalha no mapa", "Mgła na mapie", "Пелена на карте", "Саван на мапі", "Haritada Pus", "マップ上のシュラウド",
     "지도의 어둠의 장막", "地图上的瘴气", "地圖上的瘴氣", "ชราวด์บนแผนที่"},
    // ShroudIslandBorders: Settings > World Map, under HD Map: the pale rim around ground that stands out of the Shroud
    // [ON / OFF] (IsaacOscar's pull request 9, with his translations)
    {"Shroud Island Borders", "Miasma-Inselränder", "Bordures des îles de la brume", "Bordi delle isole del manto",
     "Bordes de las islas del velo", "Bordas das ilhas da mortalha", "Granice wysp mgły", "Границы островов пелены",
     "Межі островів савану", "Pus adası sınırları", "シュラウド島の境界", "어둠의 장막 섬 경계", "瘴气岛屿边界", "瘴氣島嶼邊界", "ขอบเกาะชราวด์"},
    // HintSettings: the World Map's hint bar in the stand-alone HD Map add-on, beside the key that opens its Settings
    {"Settings", "Einstellungen", "Paramètres", "Impostazioni", "Ajustes", "Configurações", "Ustawienia", "Настройки",
     "Налаштування", "Ayarlar", "設定", "설정", "设置", "設定", "การตั้งค่า"},
    // DayNightMap: Settings > World Map, under HD Map [ON / OFF]: the HD map shows its night pictures from nightfall
    // until dawn (needs the add-on's night pictures; the user, 2026-12-18)
    {"Day and Night Map", "Tag- und Nachtkarte", "Carte jour et nuit", "Mappa giorno e notte", "Mapa de día y noche",
     "Mapa de dia e noite", "Mapa dnia i nocy", "Карта дня и ночи", "Мапа дня і ночі", "Gündüz ve gece haritası", "昼夜マップ",
     "낮과 밤 지도", "昼夜地图", "晝夜地圖", "แผนที่กลางวันและกลางคืน"},
    // MapTips: Settings > World Map [ON / OFF]: the key hints along the World Map's bottom edge (the user, 2026-12-19)
    {"Map Tips", "Kartentipps", "Astuces de carte", "Suggerimenti mappa", "Consejos del mapa", "Dicas do mapa",
     "Wskazówki mapy", "Подсказки карты", "Підказки мапи", "Harita ipuçları", "マップのヒント", "지도 도움말", "地图提示", "地圖提示",
     "คำแนะนำแผนที่"},
    // QSolo
    {"Show only / restore", "Isolieren / zurück", "Isoler / rétablir", "Isola / ripristina", "Aislar / restaurar", "Isolar / restaurar", "Pokaż tylko / przywróć", "Только это / вернуть", "Лише це / відновити", "Yalnız bunu göster / geri al", "単独表示 / 元に戻す", "단독 표시 / 복원", "仅显示此项 / 恢复", "僅顯示此項 / 還原", "แสดงเฉพาะรายการนี้ / คืนค่า"},
    // QNearest
    {"Nearest / next", "Nächster / weiter", "Plus proche / suivant", "Più vicino / successivo", "Más cercano / siguiente", "Mais próximo / próximo", "Najbliższy / następny", "Ближайший / следующий", "Найближчий / наступний", "En yakın / sonraki", "最寄り / 次へ", "가장 가까운 곳 / 다음", "最近 / 下一个", "最近 / 下一個", "ใกล้สุด / ถัดไป"},
    // QRecent
    {"Recent searches", "Letzte Suchen", "Recherches récentes", "Ricerche recenti", "Búsquedas recientes", "Buscas recentes", "Ostatnie wyszukiwania", "Недавние запросы", "Недавні запити", "Son aramalar", "検索履歴", "최근 검색", "最近搜索", "最近搜尋", "การค้นหาล่าสุด"},
    // QRefill
    {"Refill", "Nachfüllung", "Retour", "Ritorno", "Reposición", "Reposição", "Odnowienie", "Обновление", "Оновлення", "Yenilenme", "補充", "재생성", "刷新", "重生", "เติมใหม่"},
    // QDisabled
    {"Timer off", "Timer aus", "Minuteur inactif", "Timer spento", "Temporizador desactivado", "Temporizador desligado", "Zegar wyłączony", "Таймер отключён", "Таймер вимкнено", "Sayaç kapalı", "タイマー無効", "타이머 꺼짐", "计时已关闭", "計時已關閉", "ปิดตัวจับเวลา"},
    // QProtected
    {"Altar zone", "Altarbereich", "Zone d’autel", "Zona altare", "Zona de altar", "Área de altar", "Strefa ołtarza", "Зона алтаря", "Зона вівтаря", "Sunak alanı", "祭壇の範囲内", "제단 구역", "祭坛范围内", "祭壇範圍內", "เขตแท่นบูชา"},
    // QNearby
    {"Respawn timer counts down\nwhen no players are nearby", "Respawn-Timer läuft, wenn\nkein Spieler in der Nähe ist", "Le délai de réapparition défile\nsi aucun joueur n’est proche", "Il timer di rigenerazione scorre\nse non ci sono giocatori vicini", "La cuenta atrás de reaparición\navanza sin jugadores cerca", "A contagem de reaparecimento\navança sem jogadores por perto", "Odliczanie do odnowienia trwa,\ngdy w pobliżu nie ma graczy", "Таймер возрождения идёт,\nкогда рядом нет игроков", "Таймер відновлення йде,\nколи поруч немає гравців", "Yakında oyuncu yokken\nyenilenme sayacı işler", "近くにプレイヤーがいない間\n再出現までの時間が減少", "근처에 플레이어가 없을 때\n재생성 시간이 줄어듭니다", "附近没有玩家时\n刷新倒计时才会走动", "附近沒有玩家時\n重生倒數才會進行", "นับเวลาถอยหลังเกิดใหม่\nเมื่อไม่มีผู้เล่นอยู่ใกล้"},
    // QReady
    {"Available again", "Wieder verfügbar", "De nouveau disponible", "Di nuovo disponibile", "Disponible de nuevo", "Disponível de novo", "Znów dostępne", "Снова доступно", "Знову доступно", "Yine mevcut", "再取得可能", "다시 획득 가능", "可再次获取", "可再次取得", "เก็บได้อีกครั้ง"},
    // HiddenBadge, ShowChestsHint, MixedBadge
    {"HIDDEN", "VERBORGEN", "MASQUÉ", "NASCOSTO", "OCULTO", "OCULTO", "UKRYTE", "СКРЫТО", "ПРИХОВАНО", "GİZLİ", "非表示", "숨김", "已隐藏", "已隱藏", "ซ่อนอยู่"},
    {"Click to show chests on this map.", "Klicken, um Truhen auf dieser Karte anzuzeigen.", "Cliquez pour afficher les coffres sur cette carte.",
     "Clicca per mostrare i forzieri su questa mappa.", "Haz clic para mostrar los cofres en este mapa.", "Clique para mostrar os baús neste mapa.",
     "Kliknij, aby pokazać skrzynie na tej mapie.", "Нажмите, чтобы показать сундуки на этой карте.", "Натисніть, щоб показати скрині на цій мапі.",
     "Bu haritadaki sandıkları göstermek için tıkla.", "クリックでこのマップの宝箱を表示します。", "클릭하여 이 지도에 상자를 표시합니다.",
     "点击在此地图上显示宝箱。", "點擊在此地圖上顯示寶箱。", "คลิกเพื่อแสดงหีบบนแผนที่นี้"},
    {"MIXED", "GEMISCHT", "MIXTE", "MISTO", "MIXTO", "MISTO", "MIESZANE", "ЧАСТЬ", "ЧАСТКОВО", "KARMA", "一部", "일부", "部分", "部分", "บางส่วน"},
    {"Show distances", "Entfernungen anzeigen", "Afficher les distances", "Mostra distanze", "Mostrar distancias", "Mostrar distâncias", "Pokaż odległości", "Показать расстояния", "Показати відстані", "Mesafeleri göster", "距離を表示", "거리 표시", "显示距离", "顯示距離", "แสดงระยะทาง"},
    {"Player name size", "Größe der Spielernamen", "Taille des noms des joueurs", "Dimensione nomi giocatori", "Tamaño de nombres de jugadores", "Tamanho dos nomes dos jogadores", "Rozmiar nazw graczy", "Размер имён игроков", "Розмір імен гравців", "Oyuncu adı boyutu", "プレイヤー名のサイズ", "플레이어 이름 크기", "玩家名称大小", "玩家名稱大小", "ขนาดชื่อผู้เล่น"},
    {"Distance size", "Entfernungsgröße", "Taille des distances", "Dimensione distanze", "Tamaño de distancias", "Tamanho das distâncias", "Rozmiar odległości", "Размер расстояний", "Розмір відстаней", "Mesafe boyutu", "距離のサイズ", "거리 크기", "距离字号", "距離字級", "ขนาดระยะทาง"},
    {"Distance text opacity", "Textdeckkraft (Entfernung)", "Opacité du texte de distance", "Opacità testo distanza", "Opacidad del texto de distancia", "Opacidade do texto de distância", "Krycie tekstu odległości", "Непрозрачность расстояния", "Непрозорість відстані", "Mesafe yazı opaklığı", "距離の文字の不透明度", "거리 글자 불투명도", "距离文字不透明度", "距離文字不透明度", "ความทึบของข้อความระยะทาง"},
    {"Distance background opacity", "Hintergrunddeckkraft (Entfernung)", "Opacité du fond de distance", "Opacità sfondo distanza", "Opacidad del fondo de distancia", "Opacidade do fundo de distância", "Krycie tła odległości", "Непрозрачность фона расстояния", "Непрозорість фону відстані", "Mesafe arka plan opaklığı", "距離の背景の不透明度", "거리 배경 불투명도", "距离背景不透明度", "距離背景不透明度", "ความทึบของพื้นหลังระยะทาง"},
    {"World map scale", "Weltkartenmaßstab", "Échelle de la carte", "Scala mappa del mondo", "Escala del mapa", "Escala do mapa", "Skala mapy świata", "Масштаб карты мира", "Масштаб карти світу", "Dünya haritası ölçeği", "世界地図の縮尺", "세계 지도 축척", "世界地图比例尺", "世界地圖比例尺", "มาตราส่วนแผนที่โลก"},
    {"Minimap scale", "Minikartenmaßstab", "Échelle de la mini-carte", "Scala minimappa", "Escala del minimapa", "Escala do minimapa", "Skala minimapy", "Масштаб мини-карты", "Масштаб мінікарти", "Mini harita ölçeği", "ミニマップの縮尺", "미니맵 축척", "小地图比例尺", "小地圖比例尺", "มาตราส่วนแผนที่ย่อ"},
    {"Preferred player color", "Bevorzugte Spielerfarbe", "Couleur préférée du joueur", "Colore preferito del giocatore", "Color preferido del jugador", "Cor preferida do jogador", "Preferowany kolor gracza", "Предпочитаемый цвет игрока", "Бажаний колір гравця", "Tercih edilen oyuncu rengi", "希望するプレイヤーの色", "선호 플레이어 색상", "首选玩家颜色", "偏好的玩家顏色", "สีผู้เล่นที่ต้องการ"},
    {"Auto", "Auto", "Auto", "Auto", "Auto", "Auto", "Auto", "Авто", "Авто", "Oto", "自動", "자동", "自动", "自動", "อัตโนมัติ"},
    // BasePhoto: Settings > World Map, under HD Map: the top-down photo of the base the player stands in, on the HD
    // map; its [UpdatePhoto] button takes it again now (Reaper8U, 2026-12-16)
    {"Base Photo", "Basisfoto", "Photo de la base", "Foto della base", "Foto de la base", "Foto da base", "Zdjęcie bazy",
     "Фото базы", "Фото бази", "Üs fotoğrafı", "拠点の写真", "기지 사진", "基地照片", "基地照片", "ภาพถ่ายฐาน"},
    // UpdatePhoto: the button on the Base Photo row
    {"Update", "Erneuern", "Actualiser", "Aggiorna", "Actualizar", "Atualizar", "Odśwież", "Обновить", "Оновити", "Yenile",
     "更新", "갱신", "更新", "更新", "อัปเดต"},
    // PhotoOpenMap: under the Base Photo row of the Settings opened while playing, after a press of [UpdatePhoto]: the
    // photo is taken behind the World Map, so it waits until the player opens it
    {"Open the World Map to take the photo.", "Öffne die Weltkarte, um das Foto aufzunehmen.",
     "Ouvrez la carte du monde pour prendre la photo.", "Apri la mappa del mondo per scattare la foto.",
     "Abre el mapa del mundo para hacer la foto.", "Abra o mapa do mundo para tirar a foto.",
     "Otwórz mapę świata, aby zrobić zdjęcie.", "Откройте карту мира, чтобы сделать снимок.",
     "Відкрийте карту світу, щоб зробити знімок.", "Fotoğrafı çekmek için dünya haritasını aç.",
     "ワールドマップを開くと撮影します。", "월드 맵을 열면 사진을 찍습니다.", "打开世界地图即可拍照。", "打開世界地圖即可拍照。",
     "เปิดแผนที่โลกเพื่อถ่ายภาพ"},
    // PhotoNotInBase: the same line while the button is grey because the player is in none of the world's bases
    {"Stand in one of your bases to update its photo.", "Stelle dich in eine deiner Basen, um ihr Foto zu erneuern.",
     "Placez-vous dans une de vos bases pour actualiser sa photo.", "Entra in una delle tue basi per aggiornarne la foto.",
     "Sitúate en una de tus bases para actualizar su foto.", "Fique em uma das suas bases para atualizar a foto dela.",
     "Stań w jednej ze swoich baz, aby odświeżyć jej zdjęcie.", "Встаньте на одной из своих баз, чтобы обновить её фото.",
     "Станьте на одній зі своїх баз, щоб оновити її фото.", "Fotoğrafını yenilemek için üslerinden birinde dur.",
     "拠点の中に立つと写真を更新できます。", "기지 안에 있으면 사진을 갱신할 수 있습니다.", "站在自己的基地内即可更新照片。", "站在自己的基地內即可更新照片。",
     "ยืนในฐานของคุณเพื่ออัปเดตภาพถ่าย"},
    // PinsFound: Pins: only what the character has found (pins_found.inl)
    {"FOUND",
     "GEFUNDEN",
     "TROUVÉ",
     "TROVATO",
     "ENCONTRADO",
     "ENCONTRADO",
     "ZNALEZIONE",
     "НАЙДЕНО",
     "ЗНАЙДЕНО",
     "BULUNAN",
     "発見済み",
     "발견함",
     "已发现",
     "已發現",
     "พบแล้ว"},
    // PinsFoundTip: what each Pins choice shows, while the pointer is on it
    {"Only what you've found: chests opened, notes read, bosses beaten, places discovered. Resources and creatures show once you've come across that kind, where you've explored.",
     "Nur, was du gefunden hast: geöffnete Truhen, gelesene Notizen, besiegte Bosse, entdeckte Orte. Rohstoffe und Kreaturen, die du schon kennst, erscheinen in erkundeten Gebieten.",
     "Seulement ce que vous avez trouvé : coffres ouverts, notes lues, boss vaincus, lieux découverts. Les ressources et créatures déjà rencontrées s'affichent là où vous avez exploré.",
     "Solo ciò che hai trovato: forzieri aperti, note lette, boss sconfitti, luoghi scoperti. Risorse e creature già incontrate appaiono dove hai esplorato.",
     "Solo lo que has encontrado: cofres abiertos, notas leídas, jefes derrotados, lugares descubiertos. Los recursos y criaturas que ya conoces aparecen donde has explorado.",
     "Só o que você encontrou: baús abertos, notas lidas, chefes derrotados, locais descobertos. Recursos e criaturas já vistos aparecem onde você explorou.",
     "Tylko to, co już znasz: otwarte skrzynie, przeczytane notatki, pokonani bossowie, odkryte miejsca. Znane surowce i stworzenia widać tam, gdzie mapa jest odkryta.",
     "Только найденное: открытые сундуки, прочитанные записки, побеждённые боссы, открытые места. Уже встреченные ресурсы и существа видны там, где вы побывали.",
     "Лише знайдене: відкриті скрині, прочитані записки, переможені боси, відкриті місця. Уже зустрінуті ресурси та істоти видно там, де ви побували.",
     "Yalnızca bulduklarınız: açılan sandıklar, okunan notlar, yenilen patronlar, keşfedilen yerler. Karşılaştığınız kaynak ve yaratıklar keşfettiğiniz bölgelerde görünür.",
     "見つけたものだけ：開けた宝箱、読んだメモ、倒したボス、発見した場所。一度出会った資源と生き物は、探索済みの範囲に表示されます。",
     "찾은 것만 표시: 연 상자, 읽은 쪽지, 처치한 보스, 발견한 장소. 한 번 접한 자원과 생물은 탐험한 지역에 표시됩니다.",
     "只显示你找到的：开过的箱子、读过的笔记、打败的首领、发现的地点。见过的资源和生物会显示在已探索的区域。",
     "只顯示你找到的：開過的箱子、讀過的筆記、打敗的首領、發現的地點。見過的資源和生物會顯示在已探索的區域。",
     "เฉพาะสิ่งที่คุณพบแล้ว: หีบที่เปิด บันทึกที่อ่าน บอสที่ปราบ สถานที่ที่ค้นพบ ทรัพยากรและสัตว์ที่เคยพบจะแสดงในพื้นที่ที่สำรวจแล้ว"},
    // PinsExploredTip
    {"Every pin where you've explored.",
     "Alle Markierungen in erkundeten Gebieten.",
     "Tous les repères là où vous avez exploré.",
     "Tutti i segnalini dove hai esplorato.",
     "Todos los marcadores donde has explorado.",
     "Todos os marcadores onde você explorou.",
     "Wszystkie znaczniki na odkrytym obszarze.",
     "Все метки там, где вы побывали.",
     "Усі мітки там, де ви побували.",
     "Keşfettiğiniz bölgelerdeki tüm işaretler.",
     "探索済みの範囲にあるすべてのピン。",
     "탐험한 지역의 모든 표식.",
     "已探索区域内的所有标记。",
     "已探索區域內的所有標記。",
     "หมุดทั้งหมดในพื้นที่ที่สำรวจแล้ว"},
    // PinsHybridTip
    {"Every pin. Gray where you haven't explored yet.",
     "Alle Markierungen. Grau, wo du noch nicht warst.",
     "Tous les repères. En gris là où vous n'avez pas encore exploré.",
     "Tutti i segnalini. Grigi dove non hai ancora esplorato.",
     "Todos los marcadores. En gris donde aún no has explorado.",
     "Todos os marcadores. Cinza onde você ainda não explorou.",
     "Wszystkie znaczniki. Szare tam, gdzie mapa nie jest odkryta.",
     "Все метки. Серые там, где вы ещё не были.",
     "Усі мітки. Сірі там, де ви ще не були.",
     "Tüm işaretler. Henüz keşfetmediğiniz yerlerde gri.",
     "すべてのピン。未探索の場所は灰色で表示。",
     "모든 표식. 아직 탐험하지 않은 곳은 회색.",
     "所有标记。未探索的地方显示为灰色。",
     "所有標記。未探索的地方顯示為灰色。",
     "หมุดทั้งหมด สีเทาในที่ที่ยังไม่ได้สำรวจ"},
    // PinsRevealAllTip
    {"Every pin, in full color.",
     "Alle Markierungen in voller Farbe.",
     "Tous les repères, en couleur.",
     "Tutti i segnalini, a colori.",
     "Todos los marcadores, a todo color.",
     "Todos os marcadores, em cores.",
     "Wszystkie znaczniki w pełnym kolorze.",
     "Все метки в полном цвете.",
     "Усі мітки в повному кольорі.",
     "Tüm işaretler, tam renkli.",
     "すべてのピンをカラーで表示。",
     "모든 표식을 원래 색으로 표시.",
     "所有标记，全彩显示。",
     "所有標記，全彩顯示。",
     "หมุดทั้งหมด สีเต็ม"},
    // RenameAltar: the marker menu's entry on your Flame Altar (the game's own words)
    {"Rename Altar",
     "Altar umbenennen",
     "Renommer l'autel",
     "Rinomina altare",
     "Renombrar altar",
     "Renomear Altar",
     "Zmień nazwę ołtarza",
     "Переименовать алтарь",
     "Перейменувати олтар",
     "Sunağı Yeniden Adlandır",
     "祭壇の名前変更",
     "제단 이름 변경",
     "重命名祭坛",
     "重新命名祭壇",
     "ตั้งชื่อแท่นบูชาใหม่"},
    // GlowSwitches: Settings > Tracking, under Hide chest glow: g_glowSwitches
    {"Glow buttons and levers",
     "Leuchten: Knöpfe & Hebel",
     "Surbrillance : boutons et leviers",
     "Bagliore: pulsanti e leve",
     "Resplandor: botones y palancas",
     "Brilho: botões e alavancas",
     "Podświetlenie: przyciski i dźwignie",
     "Подсветка: кнопки и рычаги",
     "Підсвічування: кнопки й важелі",
     "Parlama: düğmeler ve kollar",
     "ハイライト：ボタンとレバー",
     "강조 표시: 버튼과 레버",
     "高亮：按钮和拉杆",
     "高亮：按鈕和拉桿",
     "ไฮไลต์: ปุ่มและคันโยก"},
    // GlowSwitchesTip: the same, explained
    {"Double-tap the glow key: buttons, levers, pressure plates and targets near you light up too.",
     "Leuchttaste zweimal drücken: Knöpfe, Hebel, Druckplatten und Ziele in deiner Nähe leuchten mit.",
     "Appuyez deux fois sur la touche de surbrillance : boutons, leviers, plaques de pression et cibles proches s'illuminent aussi.",
     "Premi due volte il tasto del bagliore: si illuminano anche pulsanti, leve, piastre a pressione e bersagli vicini.",
     "Pulsa dos veces la tecla de resplandor: también brillan los botones, palancas, placas de presión y dianas cercanos.",
     "Pressione duas vezes a tecla de brilho: botões, alavancas, placas de pressão e alvos próximos também brilham.",
     "Naciśnij dwukrotnie klawisz podświetlenia: świecą też pobliskie przyciski, dźwignie, płyty naciskowe i cele.",
     "Дважды нажмите клавишу подсветки: рядом подсветятся и кнопки, рычаги, нажимные плиты и мишени.",
     "Двічі натисніть клавішу підсвічування: поруч засвітяться й кнопки, важелі, натискні плити та мішені.",
     "Parlama tuşuna iki kez basın: yakındaki düğmeler, kollar, basınç plakaları ve hedefler de parlar.",
     "ハイライトキーを2回押すと、近くのボタン、レバー、感圧板、的も光ります。",
     "강조 표시 키를 두 번 누르면 주변의 버튼, 레버, 발판, 표적도 빛납니다.",
     "连按两次高亮键：附近的按钮、拉杆、压力板和靶子也会亮起。",
     "連按兩次高亮鍵：附近的按鈕、拉桿、壓力板和靶子也會亮起。",
     "กดปุ่มไฮไลต์สองครั้ง: ปุ่ม คันโยก แผ่นแรงกด และเป้าที่อยู่ใกล้จะเรืองแสงด้วย"},
    // ShroudRootProgress: Settings > World Map [ON / OFF], only while Deshrouded's setting of that name is on: Deshrouded's
    // own words for it (its strings.h)
    {"Shroud Root Progress", "Miasmawurzel-Fortschritt", "Progrès : Racines de Brume", "Progressi Radici del Manto", "Progreso de Raíces del Velo", "Progresso das Raízes", "Postęp Korzeni Mgły", "Прогресс Корней Пелены", "Прогрес Коренів Савану", "Pus Kökü İlerlemesi", "シュラウドの根の進行度", "어둠의 장막 뿌리 진행도", "瘴气根进度", "瘴氣根進度", "ความคืบหน้าเหง้าชราวด์"},
    // RootNoShroud: the message on the map when the pointer is on such a root's pin (its Shroud is only underground, or it has none)
    {"No Shroud on the map belongs to this root", "Zu dieser Wurzel gehört kein Miasma auf der Karte", "Aucune Brume sur la carte n’est liée à cette racine", "Nessun Manto sulla mappa appartiene a questa radice", "Ningún Velo del mapa pertenece a esta raíz", "Nenhuma Mortalha no mapa pertence a esta raiz", "Żadna Mgła na mapie nie należy do tego korzenia", "К этому корню не относится Пелена на карте", "До цього кореня не належить Саван на мапі", "Haritada bu köke ait Pus yok", "この根に属するシュラウドはマップ上にありません", "지도에 이 뿌리에 속한 어둠의 장막이 없습니다", "地图上没有属于此根的瘴气", "地圖上沒有屬於此根的瘴氣", "ไม่มีชราวด์บนแผนที่ที่เป็นของเหง้านี้"},
    // RootsSharedFmt: the same, a root of an area that several roots share (destroyed, all)
    {"Destroy all the roots here to clear this Shroud: %d of %d", "Zerstöre alle Wurzeln hier, um dieses Miasma zu entfernen: %d von %d", "Détruisez toutes les racines ici pour dissiper cette Brume : %d sur %d", "Distruggi tutte le radici qui per dissipare questo Manto: %d di %d", "Destruye todas las raíces de aquí para despejar este Velo: %d de %d", "Destrua todas as raízes aqui para remover esta Mortalha: %d de %d", "Zniszcz wszystkie korzenie w tym miejscu, aby usunąć tę Mgłę: %d z %d", "Уничтожьте все корни здесь, чтобы убрать эту Пелену: %d из %d", "Знищіть усі корені тут, щоб прибрати цей Саван: %d із %d", "Bu Pusu temizlemek için buradaki tüm kökleri yok et: %d / %d", "ここの根をすべて破壊するとシュラウドが晴れます: %d / %d", "이곳의 뿌리를 모두 파괴하면 어둠의 장막이 걷힙니다: %d / %d", "摧毁此处所有的根即可清除这片瘴气：%d / %d", "摧毀此處所有的根即可清除這片瘴氣：%d / %d", "ทำลายเหง้าทั้งหมดที่นี่เพื่อล้างชราวด์นี้: %d / %d"},
    // HoverNameSize: Settings > World Map, under Hover Name Backgrounds: how big the name of a hovered pin is, with the
    // lines under it (50 to 150 %; Grosbrams)
    {"Hover Name Size",
     "Größe der Namen beim Zeigen",
     "Taille des noms au survol",
     "Dimensione dei nomi al passaggio",
     "Tamaño de los nombres al pasar",
     "Tamanho dos nomes ao passar",
     "Rozmiar nazw po najechaniu",
     "Размер названий при наведении",
     "Розмір назв під час наведення",
     "Üzerine gelince ad boyutu",
     "ホバー時の名前の大きさ",
     "마우스 오버 이름 크기",
     "悬停名称大小",
     "懸停名稱大小",
     "ขนาดชื่อเมื่อชี้"},
};
// clang-format on

static_assert(sizeof(kTable) / sizeof(kTable[0]) == static_cast<size_t>(Str::Count),
              "one row per Str, in order");

// Resource row names (ore_deposits.h kOreLabels, same order), for when the game's own item name can't be
// used: a row with no single item (trees), or a language set in the ini that isn't the game's.
// clang-format off
const Row kResourceNames[] = {
    {"Flintstone", "Feuerstein", "Silex", "Selce", "Pedernal", "Sílex", "Krzemień", "Кремень", "Кремінь", "Çakmaktaşı", "火打ち石", "부싯돌", "燧石", "燧石", "หินเหล็กไฟ"},
    {"Salt", "Salz", "Sel", "Sale", "Sal", "Sal", "Sól", "Соль", "Сіль", "Tuz", "塩", "소금", "盐", "鹽", "เกลือ"},
    {"Copper", "Kupfer", "Cuivre", "Rame", "Cobre", "Cobre", "Miedź", "Медь", "Мідь", "Bakır", "銅", "구리", "铜", "銅", "ทองแดง"},
    {"Clay", "Lehm", "Argile", "Argilla", "Arcilla", "Argila", "Glina", "Глина", "Глина", "Kil", "粘土", "점토", "黏土", "黏土", "ดินเหนียว"},
    {"Amber", "Bernstein", "Ambre", "Ambra", "Ámbar", "Âmbar", "Bursztyn", "Янтарь", "Бурштин", "Kehribar", "琥珀", "호박", "琥珀", "琥珀", "อำพัน"},
    {"Tin", "Zinn", "Étain", "Stagno", "Estaño", "Estanho", "Cyna", "Олово", "Олово", "Kalay", "錫", "주석", "锡", "錫", "ดีบุก"},
    {"Limestone", "Kalkstein", "Calcaire", "Calcare", "Caliza", "Calcário", "Wapień", "Известняк", "Вапняк", "Kireçtaşı", "石灰岩", "석회암", "石灰石", "石灰石", "หินปูน"},
    {"Fossilized Bone", "Versteinerter Knochen", "Os fossilisé", "Osso fossile", "Hueso fosilizado", "Osso fossilizado", "Skamieniała kość", "Окаменелая кость", "Скам'яніла кістка", "Fosilleşmiş kemik", "骨の化石", "화석화된 뼈", "骨化石", "骨化石", "กระดูกฟอสซิล"},
    {"Sulfur", "Schwefel", "Soufre", "Zolfo", "Azufre", "Enxofre", "Siarka", "Сера", "Сірка", "Kükürt", "硫黄", "유황", "硫磺", "硫磺", "กำมะถัน"},
    {"Iron", "Eisen", "Fer", "Ferro", "Hierro", "Ferro", "Żelazo", "Железо", "Залізо", "Demir", "鉄", "철", "铁", "鐵", "เหล็ก"},
    {"Lapis Lazuli", "Lapislazuli", "Lapis-lazuli", "Lapislazzuli", "Lapislázuli", "Lápis-lazúli", "Lazuryt", "Лазурит", "Лазурит", "Lacivert taşı", "ラピスラズリ", "청금석", "青金石", "青金石", "ลาพิสลาซูลี"},
    {"Coal", "Kohle", "Charbon", "Carbone", "Carbón", "Carvão", "Węgiel", "Уголь", "Вугілля", "Kömür", "石炭", "석탄", "煤炭", "煤炭", "ถ่านหิน"},
    {"Silver", "Silber", "Argent", "Argento", "Plata", "Prata", "Srebro", "Серебро", "Срібло", "Gümüş", "銀", "은", "银", "銀", "เงิน"},
    {"Amethyst", "Amethyst", "Améthyste", "Ametista", "Amatista", "Ametista", "Ametyst", "Аметист", "Аметист", "Ametist", "アメジスト", "자수정", "紫水晶", "紫水晶", "อเมทิสต์"},
    {"Obsidian", "Obsidian", "Obsidienne", "Ossidiana", "Obsidiana", "Obsidiana", "Obsydian", "Обсидиан", "Обсидіан", "Obsidyen", "黒曜石", "흑요석", "黑曜石", "黑曜石", "ออบซิเดียน"},
    {"Gold", "Gold", "Or", "Oro", "Oro", "Ouro", "Złoto", "Золото", "Золото", "Altın", "金", "금", "金", "金", "ทองคำ"},
    {"Aquamarine", "Aquamarin", "Aigue-marine", "Acquamarina", "Aguamarina", "Água-marinha", "Akwamaryn", "Аквамарин", "Аквамарин", "Akuamarin", "アクアマリン", "아쿠아마린", "海蓝宝石", "海藍寶石", "อะความารีน"},
    {"Mother of Pearl", "Perlmutt", "Nacre", "Madreperla", "Nácar", "Madrepérola", "Masa perłowa", "Перламутр", "Перламутр", "Sedef", "真珠層", "자개", "珍珠母", "珍珠母", "มุก"},
    {"Red Marble", "Roter Marmor", "Marbre rouge", "Marmo rosso", "Mármol rojo", "Mármore vermelho", "Czerwony marmur", "Красный мрамор", "Червоний мармур", "Kırmızı mermer", "赤大理石", "붉은 대리석", "红色大理石", "紅色大理石", "หินอ่อนแดง"},
    {"Diamond", "Diamant", "Diamant", "Diamante", "Diamante", "Diamante", "Diament", "Алмаз", "Алмаз", "Elmas", "ダイヤモンド", "다이아몬드", "钻石", "鑽石", "เพชร"},
    {"Celesthium", "Celesthium", "Célesthium", "Celesthium", "Celesthium", "Celesthium", "Celesthium", "Целестиум", "Целестіум", "Celesthium", "セレスティウム", "셀레스티움", "Celesthium", "Celesthium", "Celesthium"},
    {"Farm Soil", "Ackerboden", "Terre agricole", "Terra coltivabile", "Tierra de cultivo", "Solo agrícola", "Ziemia uprawna", "Пахотная земля", "Орна земля", "Tarım toprağı", "畑の土", "농토", "农田土", "農田土", "ดินเพาะปลูก"},
    {"Fertilised Farm Soil", "Gedüngter Ackerboden", "Terre agricole fertilisée", "Terra coltivabile fertilizzata", "Tierra de cultivo abonada", "Solo agrícola fertilizado", "Nawożona ziemia uprawna", "Удобренная пахотная земля", "Удобрена орна земля", "Gübrelenmiş tarım toprağı", "肥えた畑の土", "비옥한 농토", "施肥农田土", "施肥農田土", "ดินเพาะปลูกใส่ปุ๋ย"},
    {"Flower Soil", "Blumenerde", "Terreau", "Terriccio", "Tierra para flores", "Terra para flores", "Ziemia kwiatowa", "Цветочная земля", "Квіткова земля", "Çiçek toprağı", "花の土", "꽃 흙", "花土", "花土", "ดินปลูกดอกไม้"},
    {"Twigs", "Zweige", "Brindilles", "Ramoscelli", "Ramitas", "Gravetos", "Gałązki", "Ветки", "Гілки", "Dal parçaları", "小枝", "잔가지", "细枝", "細枝", "กิ่งไม้"},
    {"Bones", "Knochen", "Os", "Ossa", "Huesos", "Ossos", "Kości", "Кости", "Кістки", "Kemikler", "骨", "뼈", "骨头", "骨頭", "กระดูก"},
    {"Tar", "Teer", "Goudron", "Catrame", "Alquitrán", "Piche", "Smoła", "Смола", "Смола", "Katran", "タール", "타르", "焦油", "焦油", "น้ำมันดิน"},
    {"Toxic Slime", "Giftschleim", "Bave toxique", "Melma tossica", "Baba tóxica", "Gosma tóxica", "Toksyczny śluz", "Ядовитая слизь", "Отруйний слиз", "Zehirli balçık", "毒スライム", "독성 점액", "毒性黏液", "毒性黏液", "เมือกพิษ"},
    {"Luminous Growth", "Leuchtgewächs", "Excroissance lumineuse", "Escrescenza luminosa", "Excrecencia luminosa", "Crescimento luminoso", "Świecąca narośl", "Светящийся нарост", "Світний наріст", "Parlayan yumru", "発光体", "빛나는 덩어리", "发光菌丛", "發光菌叢", "สิ่งเรืองแสง"},
    {"Underwater Luminous Growth", "Unterwasser-Leuchtgewächs", "Excroissance lumineuse sous-marine", "Escrescenza luminosa subacquea", "Excrecencia luminosa submarina", "Crescimento luminoso subaquático", "Podwodna świecąca narośl", "Подводный светящийся нарост", "Підводний світний наріст", "Sualtı parlayan yumru", "水中の発光体", "수중 빛나는 덩어리", "水下发光菌丛", "水下發光菌叢", "สิ่งเรืองแสงใต้น้ำ"},
    {"Ice", "Eis", "Glace", "Ghiaccio", "Hielo", "Gelo", "Lód", "Лёд", "Лід", "Buz", "氷", "얼음", "冰", "冰", "น้ำแข็ง"},
    {"Gold Coins", "Goldmünzen", "Pièces d'or", "Monete d'oro", "Monedas de oro", "Moedas de ouro", "Złote monety", "Золотые монеты", "Золоті монети", "Altın paralar", "金貨", "금화", "金币", "金幣", "เหรียญทอง"},
    {"Archaic Essence", "Archaische Essenz", "Essence archaïque", "Essenza arcaica", "Esencia arcaica", "Essência arcaica", "Archaiczna esencja", "Древняя эссенция", "Давня есенція", "Kadim öz", "古代のエッセンス", "고대의 정수", "远古精华", "遠古精華", "แก่นโบราณ"},
    {"Corncob", "Maiskolben", "Épi de maïs", "Pannocchia", "Mazorca", "Espiga de milho", "Kolba kukurydzy", "Початок кукурузы", "Качан кукурудзи", "Mısır koçanı", "トウモロコシ", "옥수수", "玉米", "玉米", "ฝักข้าวโพด"},
    {"Aureolin Flower", "Aureolinblume", "Fleur d'auréoline", "Fiore di aureolina", "Flor de aureolina", "Flor de aureolina", "Kwiat aureoliny", "Ауреолиновый цветок", "Квітка ауреоліну", "Aureolin çiçeği", "オーレオリンの花", "오레올린 꽃", "金黄花", "金黃花", "ดอกออเรโอลิน"},
    {"Strawberry", "Erdbeere", "Fraise", "Fragola", "Fresa", "Morango", "Truskawka", "Клубника", "Полуниця", "Çilek", "イチゴ", "딸기", "草莓", "草莓", "สตรอว์เบอร์รี"},
    {"Forest Beet", "Waldrübe", "Betterave des bois", "Barbabietola selvatica", "Remolacha silvestre", "Beterraba silvestre", "Burak leśny", "Лесная свёкла", "Лісовий буряк", "Orman pancarı", "森のビート", "숲 비트", "森林甜菜", "森林甜菜", "บีทรูทป่า"},
    {"Flax", "Flachs", "Lin", "Lino", "Lino", "Linho", "Len", "Лён", "Льон", "Keten", "亜麻", "아마", "亚麻", "亞麻", "ป่าน"},
    {"Chamomile", "Kamille", "Camomille", "Camomilla", "Manzanilla", "Camomila", "Rumianek", "Ромашка", "Ромашка", "Papatya", "カモミール", "캐모마일", "洋甘菊", "洋甘菊", "คาโมมายล์"},
    {"Stinging Nettle", "Brennnessel", "Ortie", "Ortica", "Ortiga", "Urtiga", "Pokrzywa", "Крапива", "Кропива", "Isırgan otu", "イラクサ", "쐐기풀", "荨麻", "蕁麻", "ตำแย"},
    {"Indigo Plant", "Indigopflanze", "Indigotier", "Pianta d'indaco", "Planta de índigo", "Anileira", "Indygowiec", "Индигоноска", "Індигоноска", "Çivit bitkisi", "藍", "쪽", "木蓝", "木藍", "ต้นคราม"},
    {"Hazelnut", "Haselnuss", "Noisette", "Nocciola", "Avellana", "Avelã", "Orzech laskowy", "Лесной орех", "Лісовий горіх", "Fındık", "ヘーゼルナッツ", "헤이즐넛", "榛子", "榛果", "เฮเซลนัท"},
    {"Rooibos", "Rooibos", "Rooibos", "Rooibos", "Rooibos", "Rooibos", "Rooibos", "Ройбуш", "Ройбуш", "Rooibos", "ルイボス", "루이보스", "路易波士", "路易波士", "รอยบอส"},
    {"Bell Pepper", "Paprika", "Poivron", "Peperone", "Pimiento", "Pimentão", "Papryka", "Сладкий перец", "Солодкий перець", "Dolmalık biber", "ピーマン", "피망", "甜椒", "甜椒", "พริกหยวก"},
    {"Sage Leaves", "Salbeiblätter", "Feuilles de sauge", "Foglie di salvia", "Hojas de salvia", "Folhas de sálvia", "Liście szałwii", "Листья шалфея", "Листя шавлії", "Adaçayı yaprakları", "セージの葉", "세이지 잎", "鼠尾草叶", "鼠尾草葉", "ใบเสจ"},
    {"Sugar Cane", "Zuckerrohr", "Canne à sucre", "Canna da zucchero", "Caña de azúcar", "Cana-de-açúcar", "Trzcina cukrowa", "Сахарный тростник", "Цукрова тростина", "Şeker kamışı", "サトウキビ", "사탕수수", "甘蔗", "甘蔗", "อ้อย"},
    {"Aloe", "Aloe", "Aloès", "Aloe", "Aloe", "Babosa", "Aloes", "Алоэ", "Алое", "Aloe", "アロエ", "알로에", "芦荟", "蘆薈", "ว่านหางจระเข้"},
    {"Saffron", "Safran", "Safran", "Zafferano", "Azafrán", "Açafrão", "Szafran", "Шафран", "Шафран", "Safran", "サフラン", "사프란", "藏红花", "番紅花", "หญ้าฝรั่น"},
    {"Grapple Plant", "Greifpflanze", "Plante grappin", "Pianta rampino", "Planta garfio", "Planta-gancho", "Roślina z hakiem", "Растение-крюк", "Рослина-гак", "Kanca bitkisi", "グラップル植物", "갈고리 식물", "钩爪植物", "鉤爪植物", "พืชตะขอ"},
    {"Shadowbloom", "Schattenblüte", "Fleur d'ombre", "Fiore d'ombra", "Flor de sombra", "Flor-sombria", "Cienisty kwiat", "Теневой цветок", "Тіньовий квіт", "Gölge çiçeği", "影の花", "그림자꽃", "暗影花", "暗影花", "ดอกเงา"},
    {"Wolfsbane", "Eisenhut", "Aconit", "Aconito", "Acónito", "Acônito", "Tojad", "Аконит", "Аконіт", "Kurtboğan", "トリカブト", "투구꽃", "乌头", "烏頭", "อะโคไนต์"},
    {"Gentian", "Enzian", "Gentiane", "Genziana", "Genciana", "Genciana", "Goryczka", "Горечавка", "Тирлич", "Centiyan", "リンドウ", "용담", "龙胆", "龍膽", "เจนเชียน"},
    {"Taro", "Taro", "Taro", "Taro", "Taro", "Inhame", "Taro", "Таро", "Таро", "Gölevez", "タロイモ", "토란", "芋头", "芋頭", "เผือก"},
    {"Ginger", "Ingwer", "Gingembre", "Zenzero", "Jengibre", "Gengibre", "Imbir", "Имбирь", "Імбир", "Zencefil", "ショウガ", "생강", "生姜", "生薑", "ขิง"},
    {"Shiitake Mushroom", "Shiitake-Pilz", "Champignon shiitaké", "Fungo shiitake", "Seta shiitake", "Cogumelo shiitake", "Grzyb shiitake", "Гриб шиитаке", "Гриб шиїтаке", "Şitake mantarı", "シイタケ", "표고버섯", "香菇", "香菇", "เห็ดหอม"},
    {"Papyrus", "Papyrus", "Papyrus", "Papiro", "Papiro", "Papiro", "Papirus", "Папирус", "Папірус", "Papirüs", "パピルス", "파피루스", "纸莎草", "紙莎草", "ต้นปาปิรัส"},
    {"Algae", "Algen", "Algues", "Alghe", "Algas", "Algas", "Glony", "Водоросли", "Водорості", "Yosun", "藻", "해조류", "藻类", "藻類", "สาหร่าย"},
    {"Daylily", "Taglilie", "Hémérocalle", "Emerocallide", "Lirio de día", "Lírio-de-um-dia", "Liliowiec", "Лилейник", "Лілійник", "Gün zambağı", "デイリリー", "원추리", "萱草", "萱草", "เดย์ลิลลี่"},
    {"Thyme", "Thymian", "Thym", "Timo", "Tomillo", "Tomilho", "Tymianek", "Тимьян", "Чебрець", "Kekik", "タイム", "타임", "百里香", "百里香", "ไธม์"},
    {"Aurora Beans", "Aurorabohnen", "Haricots aurore", "Fagioli aurora", "Judías aurora", "Feijões aurora", "Fasola zorzy", "Бобы авроры", "Боби аврори", "Aurora fasulyesi", "オーロラ豆", "오로라 콩", "极光豆", "極光豆", "ถั่วออโรรา"},
    {"Prickle Pearl", "Stachelperle", "Perle épineuse", "Perla spinosa", "Perla espinosa", "Pérola espinhosa", "Kolczasta perła", "Колючая жемчужина", "Колюча перлина", "Dikenli inci", "トゲ真珠", "가시 진주", "刺珍珠", "刺珍珠", "ไข่มุกหนาม"},
    {"Grandleaf Cabbage", "Großblattkohl", "Chou à grandes feuilles", "Cavolo a foglia grande", "Col de hoja grande", "Repolho de folha grande", "Kapusta wielkolistna", "Крупнолистная капуста", "Великолиста капуста", "Büyük yapraklı lahana", "大葉キャベツ", "큰잎 양배추", "大叶卷心菜", "大葉高麗菜", "กะหล่ำใบใหญ่"},
    {"Bloomheart Fruit", "Blütenherzfrucht", "Fruit coeur-de-fleur", "Frutto cuorfiore", "Fruta corazón de flor", "Fruta coração-de-flor", "Owoc kwietnego serca", "Плод цветочного сердца", "Плід квіткового серця", "Çiçek kalbi meyvesi", "ブルームハートの実", "블룸하트 열매", "花心果", "花心果", "ผลบลูมฮาร์ท"},
    {"Fire Fly", "Glühwürmchen", "Luciole", "Lucciola", "Luciérnaga", "Vaga-lume", "Świetlik", "Светлячок", "Світлячок", "Ateş böceği", "ホタル", "반딧불이", "萤火虫", "螢火蟲", "หิ่งห้อย"},
    {"Grasshoppers", "Grashüpfer", "Sauterelles", "Cavallette", "Saltamontes", "Gafanhotos", "Koniki polne", "Кузнечики", "Коники", "Çekirgeler", "バッタ", "메뚜기", "蚱蜢", "蚱蜢", "ตั๊กแตน"},
    {"Scarab", "Skarabäus", "Scarabée", "Scarabeo", "Escarabajo", "Escaravelho", "Skarabeusz", "Скарабей", "Скарабей", "Bok böceği", "スカラベ", "스카라베", "圣甲虫", "聖甲蟲", "แมลงสคารับ"},
    {"Pillbug", "Rollassel", "Cloporte", "Porcellino di terra", "Cochinilla", "Tatuzinho", "Prosionek", "Мокрица", "Мокриця", "Tespih böceği", "ダンゴムシ", "공벌레", "鼠妇", "鼠婦", "แมลงม้วนตัว"},
    {"Frog", "Frosch", "Grenouille", "Rana", "Rana", "Rã", "Żaba", "Лягушка", "Жаба", "Kurbağa", "カエル", "개구리", "青蛙", "青蛙", "กบ"},
    {"Maggots", "Maden", "Asticots", "Larve", "Gusanos", "Larvas", "Larwy", "Личинки", "Личинки", "Kurtçuklar", "ウジ", "구더기", "蛆", "蛆", "หนอนแมลงวัน"},
    {"Springlands Trees", "Frühlingsland-Bäume", "Arbres des Terres printanières", "Alberi delle Terre Primaverili", "Árboles de las Tierras Primaverales", "Árvores das Terras Primaveris", "Drzewa Wiosennych Ziem", "Деревья Весенних земель", "Дерева Весняних земель", "Bahar Toprakları ağaçları", "春の地の木", "봄의 땅 나무", "春之地树木", "春之地樹木", "ต้นไม้ดินแดนวสันต์"},
    {"Resin Trees", "Harzbäume", "Arbres à résine", "Alberi da resina", "Árboles de resina", "Árvores de resina", "Drzewa żywiczne", "Смолистые деревья", "Смолисті дерева", "Reçine ağaçları", "樹脂の木", "수지 나무", "树脂树", "樹脂樹", "ต้นยางไม้"},
    {"Hornbeam", "Hainbuche", "Charme", "Carpino", "Carpe", "Carpino", "Grab", "Граб", "Граб", "Gürgen", "シデ", "서어나무", "鹅耳枥", "鵝耳櫪", "ต้นฮอร์นบีม"},
    {"Revelwood Trees", "Revelwood-Bäume", "Arbres de Revelwood", "Alberi di Revelwood", "Árboles de Revelwood", "Árvores de Revelwood", "Drzewa Revelwood", "Деревья Ревелвуда", "Дерева Ревелвуду", "Revelwood ağaçları", "レベルウッドの木", "레벨우드 나무", "Revelwood 树木", "Revelwood 樹木", "ต้นไม้เรเวลวูด"},
    {"Giant Trees", "Riesenbäume", "Arbres géants", "Alberi giganti", "Árboles gigantes", "Árvores gigantes", "Olbrzymie drzewa", "Гигантские деревья", "Гігантські дерева", "Dev ağaçlar", "巨木", "거대한 나무", "巨树", "巨樹", "ต้นไม้ยักษ์"},
    {"Highlands Trees", "Hochlandbäume", "Arbres des Hautes-Terres", "Alberi degli Altopiani", "Árboles de las Tierras Altas", "Árvores das Terras Altas", "Drzewa wyżynne", "Деревья нагорья", "Дерева нагір'я", "Yayla ağaçları", "高地の木", "고지대 나무", "高地树木", "高地樹木", "ต้นไม้ที่ราบสูง"},
    {"Date Palms", "Dattelpalmen", "Palmiers dattiers", "Palme da dattero", "Palmeras datileras", "Tamareiras", "Palmy daktylowe", "Финиковые пальмы", "Фінікові пальми", "Hurma ağaçları", "ナツメヤシ", "대추야자", "椰枣树", "椰棗樹", "ต้นอินทผลัม"},
    {"Albaneve Trees", "Albaneve-Bäume", "Arbres d'Albaneve", "Alberi di Albaneve", "Árboles de Albaneve", "Árvores de Albaneve", "Drzewa Albaneve", "Деревья Албанева", "Дерева Албанева", "Albaneve ağaçları", "アルバネーベの木", "알바네베 나무", "Albaneve 树木", "Albaneve 樹木", "ต้นไม้อัลบาเนเว"},
    {"Juniper", "Wacholder", "Genévrier", "Ginepro", "Enebro", "Zimbro", "Jałowiec", "Можжевельник", "Ялівець", "Ardıç", "ネズ", "노간주나무", "杜松", "杜松", "จูนิเปอร์"},
    {"Mountain Pine", "Bergkiefer", "Pin de montagne", "Pino mugo", "Pino de montaña", "Pinheiro-da-montanha", "Kosodrzewina", "Горная сосна", "Гірська сосна", "Dağ çamı", "ハイマツ", "산소나무", "山松", "山松", "สนภูเขา"},
    {"Birch", "Birke", "Bouleau", "Betulla", "Abedul", "Bétula", "Brzoza", "Берёза", "Береза", "Huş", "シラカバ", "자작나무", "桦树", "樺樹", "ต้นเบิร์ช"},
    {"Deadwood", "Totholz", "Bois mort", "Legno morto", "Madera muerta", "Madeira morta", "Martwe drewno", "Сухостой", "Сухостій", "Ölü ağaç", "枯れ木", "고사목", "枯木", "枯木", "ไม้ตาย"},
    {"Veilwater Trees", "Veilwater-Bäume", "Arbres de Veilwater", "Alberi di Veilwater", "Árboles de Veilwater", "Árvores de Veilwater", "Drzewa Veilwater", "Деревья Вейлвотера", "Дерева Вейлвотера", "Veilwater ağaçları", "ヴェイルウォーターの木", "베일워터 나무", "Veilwater 树木", "Veilwater 樹木", "ต้นไม้เวลวอเทอร์"},
    {"Mangrove", "Mangroven", "Palétuviers", "Mangrovie", "Manglares", "Mangues", "Namorzyny", "Мангровые деревья", "Мангрові дерева", "Mangrov", "マングローブ", "맹그로브", "红树", "紅樹", "ต้นโกงกาง"},
    {"Coconut Palms", "Kokospalmen", "Cocotiers", "Palme da cocco", "Cocoteros", "Coqueiros", "Palmy kokosowe", "Кокосовые пальмы", "Кокосові пальми", "Hindistan cevizi ağaçları", "ココヤシ", "코코넛 야자", "椰子树", "椰子樹", "ต้นมะพร้าว"},
    {"Licuala Palms", "Licuala-Palmen", "Palmiers licuala", "Palme licuala", "Palmeras licuala", "Palmeiras licuala", "Palmy licuala", "Пальмы ликуала", "Пальми лікуала", "Licuala palmiyeleri", "リクアラヤシ", "리쿠알라 야자", "圆叶轴榈", "圓葉軸櫚", "ปาล์มพัด"},
    {"Bamboo", "Bambus", "Bambou", "Bambù", "Bambú", "Bambu", "Bambus", "Бамбук", "Бамбук", "Bambu", "竹", "대나무", "竹子", "竹子", "ไผ่"},
    {"Coffee Trees", "Kaffeebäume", "Caféiers", "Piante di caffè", "Cafetos", "Cafeeiros", "Kawowce", "Кофейные деревья", "Кавові дерева", "Kahve ağaçları", "コーヒーの木", "커피나무", "咖啡树", "咖啡樹", "ต้นกาแฟ"},
    {"Return Beacon", "Rückkehrleuchtfeuer", "Balise de retour", "Faro del ritorno", "Baliza de retorno", "Farol de retorno", "Latarnia powrotu", "Маяк возвращения", "Маяк повернення", "Dönüş işareti", "帰還のビーコン", "귀환 신호기", "返回信标", "返回信標", "สัญญาณกลับ"},
    {"Water Well", "Brunnen", "Puits", "Pozzo", "Pozo", "Poço", "Studnia", "Колодец", "Криниця", "Kuyu", "井戸", "우물", "水井", "水井", "บ่อน้ำ"},
    {"Water Barrel", "Wasserfass", "Tonneau d'eau", "Barile d'acqua", "Barril de agua", "Barril de água", "Beczka z wodą", "Бочка с водой", "Бочка з водою", "Su fıçısı", "水樽", "물통", "水桶", "水桶", "ถังน้ำ"},
    {"Lore Note", "Notiz", "Note", "Nota", "Nota", "Nota", "Notatka", "Записка", "Записка", "Not", "メモ", "쪽지", "笔记", "筆記", "บันทึก"},
    {"Boss", "Boss", "Boss", "Boss", "Jefe", "Chefe", "Boss", "Босс", "Бос", "Boss", "ボス", "보스", "首领", "首領", "บอส"},
    {"Unique Weapons", "Einzigartige Waffen", "Armes uniques", "Armi uniche", "Armas únicas", "Armas únicas", "Unikatowa broń", "Уникальное оружие", "Унікальна зброя", "Eşsiz silahlar", "ユニーク武器", "고유 무기", "独特武器", "獨特武器", "อาวุธพิเศษ"},
    {"Unique Equipment", "Einzigartige Ausrüstung", "Équipement unique", "Equipaggiamento unico", "Equipo único", "Equipamento único", "Unikatowy ekwipunek", "Уникальное снаряжение", "Унікальне спорядження", "Eşsiz ekipman", "ユニーク装備", "고유 장비", "独特装备", "獨特裝備", "อุปกรณ์พิเศษ"},
    {"Collectibles", "Sammlerstücke", "Objets de collection", "Collezionabili", "Coleccionables", "Colecionáveis", "Przedmioty kolekcjonerskie", "Коллекционные предметы", "Колекційні предмети", "Koleksiyon parçaları", "コレクション品", "수집품", "收藏品", "收藏品", "ของสะสม"},
    // ("Fell" in the game's own word for each language: Brut, Déchus, Caduti, Caídos, Splugawieni, павших, ...; it was left in
    // English in 7 of them, reported for Russian by mano1b)
    {"Fell Summoning Stone", "Brut-Beschwörungsstein", "Pierre d'invocation des Déchus", "Pietra di evocazione dei Caduti", "Piedra de invocación de los Caídos", "Pedra de invocação dos Caídos", "Kamień przywołania Splugawionych", "Камень призыва павших", "Камінь виклику занепалих", "Düşmüş çağırma taşı", "フェル召喚石", "타락자 소환석", "瘴气魔召唤石", "霧鎖族召喚石", "หินอัญเชิญเฟลล์"},
    {"Gloomberry", "Düsterbeere", "Baie lugubre", "Bacca cupa", "Baya lúgubre", "Baga sombria", "Mroczna jagoda", "Мрачная ягода", "Похмура ягода", "Kasvet meyvesi", "グルームベリー", "음울한 열매", "幽暗浆果", "幽暗漿果", "เบอร์รีมืดมน"},
    {"Midnight Lily", "Mitternachtslilie", "Lys de minuit", "Giglio di mezzanotte", "Lirio de medianoche", "Lírio da meia-noite", "Lilia północy", "Полуночная лилия", "Опівнічна лілія", "Gece yarısı zambağı", "真夜中の百合", "한밤의 백합", "午夜百合", "午夜百合", "ลิลลี่เที่ยงคืน"},
    {"Calla Luna", "Calla Luna", "Calla Luna", "Calla Luna", "Calla Luna", "Calla Luna", "Calla Luna", "Калла Луна", "Калла Луна", "Calla Luna", "カラ・ルナ", "칼라 루나", "月光马蹄莲", "月光馬蹄蓮", "คาลลาลูนา"},
    {"Glimmer Gentian", "Schimmerenzian", "Gentiane scintillante", "Genziana luccicante", "Genciana destellante", "Genciana cintilante", "Migoczący goryczka", "Мерцающая горечавка", "Мерехтлива тирлич", "Pırıltılı centiyane", "きらめくリンドウ", "반짝이는 용담", "微光龙胆", "微光龍膽", "เจนเชียนระยิบระยับ"},
    {"Stapelia Starflower", "Stapelia-Sternblume", "Stapélie étoilée", "Stapelia stellata", "Estapelia estrellada", "Estapélia estrelada", "Stapelia gwiaździsta", "Звёздная стапелия", "Зоряна стапелія", "Yıldız stapelya", "スタペリアの星花", "스타펠리아 별꽃", "星花犀角", "星花犀角", "สตาเพเลียดาว"},
    {"Passionflower", "Passionsblume", "Passiflore", "Passiflora", "Pasionaria", "Maracujá-flor", "Męczennica", "Пассифлора", "Пасифлора", "Çarkıfelek", "トケイソウ", "시계꽃", "西番莲", "西番蓮", "เสาวรส"},
    {"Gleam Root", "Glanzwurzel", "Racine lumineuse", "Radice lucente", "Raíz brillante", "Raiz cintilante", "Lśniący korzeń", "Сияющий корень", "Сяючий корінь", "Parıltı kökü", "グリームルート", "빛나는 뿌리", "微光根", "微光根", "รากเรืองแสง"},
    {"Crocodile", "Krokodil", "Crocodile", "Coccodrillo", "Cocodrilo", "Crocodilo", "Krokodyl", "Крокодил", "Крокодил", "Timsah", "ワニ", "악어", "鳄鱼", "鱷魚", "จระเข้"},
    {"Wasp Swarm", "Wespenschwarm", "Essaim de guêpes", "Sciame di vespe", "Enjambre de avispas", "Enxame de vespas", "Rój os", "Осиный рой", "Осиний рій", "Eşek arısı sürüsü", "スズメバチの群れ", "말벌 떼", "黄蜂群", "黃蜂群", "ฝูงตัวต่อ"},
};
// clang-format on

// Steam's language codes, by Lang.
const char* const kSteamCodes[kLangs] = {
    "english", "german", "french", "italian", "spanish", "brazilian", "polish", "russian", "ukrainian", "turkish",
    "japanese", "koreana", "schinese", "tchinese", "thai",
};

Lang g_lang = Lang::English;
bool g_decided = false;
bool g_followsGame = false;
Lang g_gameLang = Lang::English; // the language of the game's own text
bool g_gameKnown = false;        // ... read from that text (else from Steam)
uint64_t g_lookAt = 0;            // when that text is looked at next

// The game's own words that tell its language: "Wooden Chest", "Lever" and "Rename Altar" read differently in every
// one of its 15 (tests/test_lang.cpp). Its Language setting (Settings > Gameplay) goes over Steam's game language, which
// is all the mod used to ask (hshemaleh, 2026-12-25), and by the text shown it doesn't matter where the choice is kept.
struct GameWord {
    uint32_t loca;
    const char* text[kLangs];
};
constexpr GameWord kGameWords[] = {
    {725466433u, {"Wooden Chest", "Holztruhe", "Coffre en bois", "Cassa di legno", "Cofre de madera", "Baú de Madeira", "Drewniana skrzynia",
                  "Деревянный сундук", "Дерев'яна скриня", "Ahşap Sandık", "木製の箱", "목재 상자", "木箱子", "木製箱子", "หีบไม้"}},
    {1106807260u, {"Lever", "Hebel", "Levier", "Leva", "Palanca", "Alavanca", "Dźwignia", "Рычаг", "Важель", "Kaldıraç", "レバー", "레버", "拉杆",
                   "拉桿", "คันโยก"}},
    {2105377059u, {"Rename Altar", "Altar umbenennen", "Renommer l'autel", "Rinomina altare", "Renombrar altar", "Renomear Altar",
                   "Zmień nazwę ołtarza", "Переименовать алтарь", "Перейменувати олтар", "Sunağı Yeniden Adlandır", "祭壇の名前変更",
                   "제단 이름 변경", "重命名祭坛", "重新命名祭壇", "ตั้งชื่อแท่นบูชาใหม่"}},
};
bool LangFromGameText(GameTextFn gameText, Lang& out) {
    char text[96];
    for (const GameWord& w : kGameWords) {
        if (!gameText || !gameText(w.loca, text, sizeof(text))) continue;
        for (int i = 0; i < kLangs; ++i)
            if (std::strcmp(text, w.text[i]) == 0) { out = static_cast<Lang>(i); return true; }
    }
    return false;
}

bool LangFromCode(const char* code, Lang& out) {
    if (!code || !*code) return false;
    char lower[32]{};
    for (size_t i = 0; i + 1 < sizeof(lower) && code[i]; ++i) {
        const char c = code[i];
        lower[i] = (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
    }
    for (int i = 0; i < kLangs; ++i) {
        if (std::strcmp(lower, kSteamCodes[i]) == 0) { out = static_cast<Lang>(i); return true; }
    }
    // Steam languages the game has no text for, mapped to the nearest one it does.
    if (std::strcmp(lower, "latam") == 0) { out = Lang::Spanish; return true; }
    if (std::strcmp(lower, "portuguese") == 0) { out = Lang::Brazilian; return true; }
    return false;
}

using SteamAppsFn = void* (*)();
using GameLanguageFn = const char* (*)(void* apps);

// The game's Steam language; null while Steam is not up yet.
const char* SteamGameLanguage() {
    HMODULE steam = GetModuleHandleW(L"steam_api64.dll");
    if (!steam) return nullptr;
    auto apps = reinterpret_cast<SteamAppsFn>(GetProcAddress(steam, "SteamAPI_SteamApps_v009"));
    if (!apps) apps = reinterpret_cast<SteamAppsFn>(GetProcAddress(steam, "SteamAPI_SteamApps_v008"));
    auto language = reinterpret_cast<GameLanguageFn>(GetProcAddress(steam, "SteamAPI_ISteamApps_GetCurrentGameLanguage"));
    if (!apps || !language) return nullptr;
    void* a = apps();
    return a ? language(a) : nullptr;
}

uint32_t NextCodepoint(const unsigned char*& p) {
    uint32_t c = *p++;
    if (c < 0x80) return c;
    int extra = (c >= 0xf0) ? 3 : (c >= 0xe0) ? 2 : (c >= 0xc0) ? 1 : 0;
    c &= (extra == 3) ? 0x07 : (extra == 2) ? 0x0f : 0x1f;
    while (extra-- > 0 && (*p & 0xc0) == 0x80) c = (c << 6) | (*p++ & 0x3f);
    return c;
}

bool IsWide(uint32_t c) {
    return (c >= 0x1100 && c <= 0x115f) || (c >= 0x2e80 && c <= 0xa4cf) || (c >= 0xac00 && c <= 0xd7a3) ||
           (c >= 0xf900 && c <= 0xfaff) || (c >= 0xff00 && c <= 0xff60);
}

bool IsThaiMark(uint32_t c) {
    return c == 0x0e31 || (c >= 0x0e34 && c <= 0x0e3a) || (c >= 0x0e47 && c <= 0x0e4e);
}

} // namespace

bool EnsureLanguage(const char* configPath, GameTextFn gameText) {
    const uint64_t now = GetTickCount64();
    if (g_decided && now < g_lookAt) return false;
    g_lookAt = now + 2000;
    if (LangFromGameText(gameText, g_gameLang)) g_gameKnown = true;
    if (!g_decided && configPath && *configPath) {
        char setting[32]{};
        GetPrivateProfileStringA("General", "Language", "auto", setting, sizeof(setting), configPath);
        Lang forced{};
        if (LangFromCode(setting, forced)) {
            g_lang = forced;
            g_decided = true;
            return true;
        }
    }
    if (g_decided && !g_followsGame) return false; // named in the ini
    Lang lang = g_gameLang;
    if (!g_gameKnown) { // (before the game has its text up)
        if (g_decided) return false;
        const char* steam = SteamGameLanguage();
        if (!steam) return false; // ask again next frame
        if (!LangFromCode(steam, lang)) lang = Lang::English;
    }
    const bool changed = !g_decided || lang != g_lang;
    g_lang = lang;
    g_followsGame = true;
    g_decided = true;
    return changed;
}

bool Decided() { return g_decided; }

bool FollowsGame() { return g_followsGame; }

bool GameTextInCurrentLanguage() {
    if (g_followsGame) return true;
    if (g_gameKnown) return g_gameLang == g_lang;
    static int known = -1; // -1 not asked yet (Steam not up), else 0 / 1
    if (known < 0) {
        const char* steam = SteamGameLanguage();
        if (!steam) return false;
        Lang game{};
        known = (LangFromCode(steam, game) ? game : Lang::English) == g_lang ? 1 : 0;
    }
    return known == 1;
}

size_t ResourceNameCount() { return sizeof(kResourceNames) / sizeof(kResourceNames[0]); }

const char* ResourceName(size_t index) {
    if (index >= ResourceNameCount()) return nullptr;
    const char* text = kResourceNames[index][static_cast<int>(g_lang)];
    return (text && *text) ? text : kResourceNames[index][0];
}

// The rows after the Ground rows (ore_deposits.h, from kLatePlantsFirst: plants, the Moth bait row, then Date and Yucca Fruit), in
// the game's own words: each item's
// name, and for the banana plants the game's names of its two fruits.
// clang-format off
const Row kLatePlantNames[] = {
    {"Chanterelle", "Pfifferling", "Chanterelle", "Finferlo", "Rebozuelo", "Cantarelo", "Kurka", "Лисичка", "Лисичка", "Horozmantarı", "シャンテレール", "살구버섯", "鸡油菌", "雞油菌", "เห็ดชานเทอเรล"},
    {"Raw Rice", "Ungekochter Reis", "Riz cru", "Riso crudo", "Arroz crudo", "Arroz Cru", "Surowy ryż", "Сырой рис", "Сирий рис", "Pirinç", "生米", "생쌀", "生米", "生米", "ข้าวสาร"},
    {"Banana / Plantain", "Banane / Kochbanane", "Banane / Plantain", "Banana / Platano", "Plátano / Plátano macho", "Banana / Banana-da-terra", "Banan / Plantan", "Банан / Плантан", "Банан / Подорожник", "Muz / Yemeklik Muz", "バナナ / プランテン", "바나나 / 플랜테인", "香蕉 / 大蕉", "香蕉 / 大蕉", "กล้วย / กล้าย"},
    {"Moth", "Motte", "Papillon de nuit", "Falena", "Polilla", "Mariposa", "Ćma", "Мотылек", "Метелик", "Güve", "蛾", "나방", "飞蛾", "蛾", "ผีเสื้อกลางคืน"},
    {"Date", "Dattel", "Datte", "Dattero", "Dátil", "Tâmara", "Daktyl", "Финик", "Фінік", "Hurma", "デーツ", "대추야자", "椰枣", "椰棗", "อินทผาลัม"},
    {"Yucca Fruit", "Yucca-Frucht", "Fruit du yucca", "Frutto della yucca", "Yuca", "Macaxeira", "Owoc jukki", "Плод юкки", "Плід юкки", "Yuka Meyvesi", "ユッカの果実", "실난초 과일", "丝兰果", "絲蘭果", "ผลยัคคา"},
    // Roads (the Surface rows, kSurfaceFirst: Ground category, painted from roads.bin)
    {"Roads", "Straßen", "Routes", "Strade", "Caminos", "Estradas", "Drogi", "Дороги", "Дороги", "Yollar", "道", "도로", "道路", "道路", "ถนน"},
    {"Surface Water", "Oberflächenwasser", "Eaux de surface", "Acque superficiali", "Aguas superficiales", "Águas superficiais", "Wody powierzchniowe", "Поверхностные воды", "Поверхневі води", "Yüzey suyu", "地表水", "지표수", "地表水", "地表水", "น้ำผิวดิน"},
    // Pearl (kLateMaterialsFirst: the underwater clams, Materials category): the game's Pearl item text
    {"Pearl", "Perle", "Perle", "Perla", "Perla", "Pérola", "Perła", "Жемчужина", "Перлина", "İnci", "真珠", "진주", "珍珠", "珍珠", "ไข่มุก"},
    {}, {}, // Survivor Souls, Hourglass Capsule: the row's own label
    // Beehive (kHivesFirst: the wild hives in trees, Materials category): the game's name of them
    {"Beehive", "Bienenstock", "Ruche", "Alveare", "Colmena", "Colmeia", "Ul", "Пчелиный улей", "Вулик", "Arı Kovanı", "養蜂箱", "벌집", "蜂巢", "蜂巢", "รังผึ้ง"},
};
// clang-format on

const char* LatePlantName(size_t index) {
    if (index >= sizeof(kLatePlantNames) / sizeof(kLatePlantNames[0])) return nullptr;
    const char* text = kLatePlantNames[index][static_cast<int>(g_lang)];
    return (text && *text) ? text : kLatePlantNames[index][0];
}

Lang Current() { return g_lang; }

const char* SteamCode(Lang lang) {
    const int i = static_cast<int>(lang);
    return (i >= 0 && i < kLangs) ? kSteamCodes[i] : "english";
}

const char* T(Str s) {
    const Row& row = kTable[static_cast<int>(s)];
    const char* text = row[static_cast<int>(g_lang)];
    return (text && *text) ? text : row[0];
}

std::string FormatMatches(size_t count) {
    char buf[96]{};
    if (g_lang == Lang::English) {
        std::snprintf(buf, sizeof(buf), "%zu match%s", count, count == 1 ? "" : "es");
    } else {
        std::snprintf(buf, sizeof(buf), T(Str::MatchesFmt), count);
    }
    return buf;
}

int g_clockFormat = -1;
void SetClockFormat(int format) { g_clockFormat = format; }
bool Uses12HourClock() { return g_clockFormat < 0 ? g_lang == Lang::English : g_clockFormat == 0; }

bool TallScript() {
    return g_lang == Lang::Japanese || g_lang == Lang::Korean || g_lang == Lang::SChinese ||
           g_lang == Lang::TChinese || g_lang == Lang::Thai;
}

float TextWidth(const char* utf8) {
    if (!utf8) return 0.0f;
    float w = 0.0f;
    const auto* p = reinterpret_cast<const unsigned char*>(utf8);
    while (*p) {
        const uint32_t c = NextCodepoint(p);
        if (c == ' ') w += 5.0f;
        else if (c == 'I' || c == 'J' || c == 'i' || c == 'j' || c == 'l' || c == '.' || c == ',' || c == ':' ||
                 c == '\'' || c == '!' || c == '|' || c == 0x0130 || c == 0x0131) w += 5.5f;
        else if (c == 'f' || c == 't' || c == 'r' || c == '(' || c == ')' || c == '[' || c == ']' || c == '/' ||
                 c == '-') w += 6.5f;
        // Cyrillic is wider in the game's font than Latin (measured on the Russian panel)
        else if (c == 0x0416 || c == 0x0428 || c == 0x0429 || c == 0x042b || c == 0x042e) w += 20.0f;
        else if (c == 0x0436 || c == 0x0448 || c == 0x0449 || c == 0x044b || c == 0x044e) w += 14.5f;
        else if ((c >= 0x0400 && c <= 0x042f) || (c >= 0x0490 && c <= 0x04ff && (c % 2) == 0)) w += 17.0f;
        else if ((c >= 0x0430 && c <= 0x045f) || (c >= 0x0490 && c <= 0x04ff)) w += 11.5f;
        else if (c == 'M' || c == 'W' || c == 'm' || c == 'w') w += 16.0f;
        else if (c >= '0' && c <= '9') w += 10.0f;
        else if ((c >= 'A' && c <= 'Z') || (c >= 0x00c0 && c <= 0x00de) || (c >= 0x0100 && c <= 0x017f && (c % 2) == 0))
            w += 14.0f;
        else if (IsWide(c)) w += 24.0f; // measured on the Japanese panel
        else if (IsThaiMark(c)) w += 0.0f;
        else if (c >= 0x0e00 && c <= 0x0e7f) w += 12.5f; // measured on the Thai panel
        else w += 9.0f;
    }
    return w;
}

size_t Columns(const std::string& utf8) {
    size_t cols = 0;
    const auto* p = reinterpret_cast<const unsigned char*>(utf8.c_str());
    while (*p) {
        const uint32_t c = NextCodepoint(p);
        cols += IsWide(c) ? 2 : (IsThaiMark(c) ? 0 : 1);
    }
    return cols;
}

std::string TruncateColumns(const std::string& utf8, size_t maxColumns) {
    if (Columns(utf8) <= maxColumns) return utf8;
    const size_t budget = maxColumns > 2 ? maxColumns - 2 : 0;
    size_t cols = 0;
    const auto* start = reinterpret_cast<const unsigned char*>(utf8.c_str());
    const auto* p = start;
    const unsigned char* cut = start;
    while (*p) {
        const auto* before = p;
        const uint32_t c = NextCodepoint(p);
        const size_t w = IsWide(c) ? 2 : (IsThaiMark(c) ? 0 : 1);
        if (cols + w > budget) break;
        cols += w;
        cut = p;
        (void)before;
    }
    std::string out(utf8, 0, static_cast<size_t>(cut - start));
    while (!out.empty() && (out.back() == ' ' || out.back() == '-')) out.pop_back();
    return out + "..";
}

std::string ToLowerUtf8(const std::string& utf8) {
    if (utf8.empty()) return utf8;
    const int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    if (wlen <= 0) return utf8;
    std::wstring w(static_cast<size_t>(wlen), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), w.data(), wlen);
    LCMapStringEx(LOCALE_NAME_INVARIANT, LCMAP_LOWERCASE, w.data(), wlen, w.data(), wlen, nullptr, nullptr, 0);
    const int len = WideCharToMultiByte(CP_UTF8, 0, w.data(), wlen, nullptr, 0, nullptr, nullptr);
    if (len <= 0) return utf8;
    std::string out(static_cast<size_t>(len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), wlen, out.data(), len, nullptr, nullptr);
    return out;
}

} // namespace umm_lang
