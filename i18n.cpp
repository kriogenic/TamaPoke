#include "i18n.h"
#include "pet.h"        // MED_COUNT
#include <Preferences.h>

Lang gLang = LANG_DEFAULT;

// String table [language][id], in Lang order. Latin accents go
// in CP437 octal, one byte each (see i18n.h). nullptr = English is used.
static const char *const STRINGS[LANG_COUNT][STR_COUNT] = {
  // ---------------- EN ----------------
  {
    "Evolving!", "Yum yum!", "It likes it!", "It's hungry!", "Needs a bath!",
    "Worn out...", "Feeling sad...", "A bit chubby...", "It's SHINY!!", "It's happy",
    "THANKS! See you at the farm", "It ran away...", "Bye! Waving goodbye...",
    "EGG", "Legendary egg!?", "Rare egg!", "Tap the egg...", "It moves!", "Almost there!",
    "POKEDEX %u/1025",
    "%s%s Lv.%u",
    "Release %s?", "YES", "NO",
    "SETTINGS", "swipe up: back", "Lang",
    "MEDAL!", "AWESOME!", "%u DAY STREAK!",
    "STREAK %u  best %u", "BOND",
    "AGE %lu days", "tap name: rename",
    "ABILITY", "STR", "END", "SPD", "WGT",
    "MEDALS %d/%d", "tap: back",
    "NAME:", "tap: back",
    "FOOD", "JOY", "ENE", "HYG",
    "PROGRESS", "Lv.%u", "%u min to Lv.%u", "EVOLUTION", "Final form",
    "Ready to evolve!", "All needs >=40 to evolve",
    "Evolves in %ud %uh", "Slip-ups: %u",
    "SND ON", "SND OFF",
    "EVOLVE!", "%s wants to retire", "%s feels abandoned...",
    "Evolve?", "Keep form", "Retire to the farm?", "To the farm", "Stay together",
    "Choose your starter",
    "No sprites", "Load them onto the SD",

    "Feeling sick...",

    "Collect", "Release", "FARM %u", "Farm is empty", "Swap in", "Hatch the egg first",
    "Off to the farm!",

    "Needs an SD card",

    "KANTO", "JOHTO", "HOENN", "SINNOH", "UNOVA", "KALOS", "ALOLA", "GALAR", "PALDEA",

    "SHOP  %ld", "BAG",
    "CANDY", "MEDICINE", "STR POTION", "SPD POTION", "CHARM",
    "EGG", "RARE EGG", "LEGEND EGG",
    "Bought!", "Not enough points", "None left - shop", "Done!", "Already at max", "Not sick",
    "Used on next egg",
    "Only with no partner", "No partner", "Pick an egg", "SHOP",

    "%u games %u wins", "+%ld points", "New record!",

    "WI-FI", "Phone: join TamaPoke", "open 192.168.4.1", "Wi-Fi saved", "Syncing chess...",
    "Sync failed",
    "Happy New Year!", "Happy Lunar New Year!", "Lantern Festival!", "Happy Valentine's!",
    "Happy Easter!", "Happy Mother's Day!", "Dragon Boat Festival!", "Happy Father's Day!",
    "Happy Canada Day!", "Mid-Autumn Festival!", "Happy Thanksgiving!", "Happy Halloween!",
    "Merry Christmas!", "Happy Birthday %s!",
    "%s DEX DONE!", "+%d pts  Shiny egg!", "SHINY LEGEND",
    "Loves the rain!", "Hates the rain...", "Snow! Yay!", "Brr... so cold", "Lovely sunshine!",
    "STEPS TODAY %lu",
    "ALBUM", "ALBUM %d", "No memories yet",
    "Retired to the farm", "Ran away", "Released", "To the farm",
    "Easygoing", "Glutton", "Playful", "Tidy", "Lazy",
    "Good morning!", "Getting sleepy...", "I want a berry...", "Bath time?", "Play with me!",
    "So tired...", "You won %u games!", "Good games yesterday!", "I love you, %s!", "Hi!",
    "My tummy rumbles", "Let's play!", "I like being clean", "Five more minutes", "What a nice day",
    "Bow", "Flower", "Cap", "Witch hat", "Top hat", "Crown",
    "ACCESSORIES", "OWNED", "WEARING", "Put on!", "Taken off",
    "%s came to visit!",
    "No backup yet", "Restore this backup?", "Restoring...",
    "So comfy~", "FARM HARVEST!", "+%u pts",
    "Hehe~", "Giggle giggle!", "Haha, that tickles!", "Hey, stop it!", "Wheee!",
    "Yummy!", "So fun!", "*big stretch*", "Took my medicine!",
    "EVO POTION", "Not needed now",
    "LOCKED", "Register every egg Pokemon of", "NEW REGION!",
    "energy drains %u%% slower", "joy drains %u%% slower", "gets sick %u%% less",
    "%u/%u", "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT",
    "STATS", "Raised", "Pokedex", "Shiny", "Regions open", "Regions done", "Best streak", "Medals",
    "Steps", "Chess points", "Farm",
    "tap: open",
    "SYNC NOW", "No new games",
    "also your chess.com name", "Set chess.com name in WI-FI",
    "10,000 steps! +10 pts",
    "ACTIVITIES", "TOURNAMENT", "Win a Mega Stone", "Asleep...", "swipe right: back",
    "MEGA STONE", "MEGA %s%s", "No Mega form", "Already Mega", "MEGA EVOLVED!", "Back to normal",
    "100m DASH", "HURDLES", "50m SWIM", "LONG JUMP", "HIGH JUMP",
    "Speed counts", "Speed and spring", "Speed and stamina", "Power and speed", "Power counts",
    "tap: start", "GO!", "GOLD!", "SILVER", "BRONZE",
    "Got a Mega Stone!", "Today's stone is won", "%u.%u s", "%u.%02u m", "vs %s & %s", "Too tired", "YOU",
    "Bonus: Electric, Fighting", "Bonus: Fighting, Bug", "Bonus: Water, Ice", "Bonus: Fighting, Flying",
    "Bonus: Flying, Psychic", "You +%u%%", "You -%u%%",
    "In the grass: ",
    "Phone steps code",
    "WEIGHTS", "CLIMBING", "DIVING", "SKATING",
    "TORCH RUN", "TRAIL RUN", "Power counts", "Power and speed",
    "Technique counts", "Speed counts", "Stamina counts", "A bit of everything",
    "Bonus: Fighting, Steel, Rock", "Bonus: Rock, Ground, Bug", "Bonus: Water, Psychic, Flying", "Bonus: Ice, Fairy",
    "Bonus: Fire, Dragon", "Bonus: Dark, Ghost, Poison", "%u kg", "%u.%u pts",
    "%u:%02u", "GYMS", "%s GYMS", "Badges %u/8",
    "LEAGUE", "CHAMPION", "swipe: regions", "Win all 8 badges first",
    "Already tried today", "Win the badge before", "Need 2 in the farm", "Elite Four",
    "Champion", "CHALLENGE", "REMATCH", "PICK 2",
    "NEXT", "LINEUP", "Tap yours to swap", "START",
    "%s  Round %u/3", "You win!", "You lose", "tap: continue",
    "Got the %s!", "Also: %s", "Lost. Try again tomorrow", "CHAMPION!",
    "League over. Try tomorrow", "Normal", "Fire", "Water",
    "Grass", "Electric", "Ice", "Fighting",
    "Poison", "Ground", "Flying", "Psychic",
    "Bug", "Rock", "Ghost", "Dragon",
    "Dark", "Steel", "Fairy",
    "%u badges",
    "FUN", "Fish, grow, dig...", "FUN  %ld", "ORCHARD",
    "FISHING", "MINING", "TREASURE", "Grass Bug Ground Poison Fairy",
    "Needs Water Ice Dragon", "Needs Rock Steel Fighting Fire", "Normal Fly Elec Psy Ghost Dark", "%u can go",
    "%u pts", "Won at chess: double luck!", "Played chess: +1 loot", "Play chess for good luck",
    "WHO GOES?", "Out treasure hunting", "%u min left", "%u h left",
    "%u ready", "Back! Collect", "PLANT", "WATER",
    "HARVEST", "Watered", "Ripe!", "Clock not set yet",
    "CAST", "Wait for a bite...", "Now! Tap!", "Great catch!",
    "Just a small one", "DIG", "Tap the rock!", "SET OFF",
    "Back in 1 hour", "COLLECT", "Someone is already out", "You got",
    "STR FRUIT", "END FRUIT", "SPD FRUIT", "GOLD FRUIT",
    "FISH", "PEARL", "MEGA SHARD", "WATER EGG",
    "FOSSIL EGG", "Full today: just a snack", "10 shards = 1 Mega Stone", "STR +3",
    "END +3", "SPD +3", "All +3, so happy!", "So happy!",
    "Yum, so full!",
    "FARM", "%u Pokemon", "RESTORE", "x%u",
    "Good at: %s, %s", "HP %u  ATK %u  DEF %u  SPD %u", "STR %u  END %u  SPD %u", "Try other teammates,",
    "or train with fruits", "Badges", "League titles", "Fun finds",
    "%u h", "%u min",
    "Buy for %u pts?", "Spend %u pts?",
    "POINTS  %ld", "This week", "Chess +%u (won %u)", "Steps +%u  Other +%u", "Shop -%u  Fun -%u",
    "Last week: +%u  -%u", "Most points came from chess!", "Play chess to earn more", "LAST WEEK", "Chess +%u, spent %u",
    "HOCKEY", "%u min today, +%u pts", "%u min today (max reached)",
    "FRIENDS", "Put boards together", "Looking for friends...", "Nobody here yet", "Tap: be friends",
    "Friend, connected", "Friend", "Pair again", "Too far", "Needs update",
    "%s's trainer", "Be friends?", "wants to be friends", "Waiting for YES...",
    "Same on both boards?", "Friends with %s!", "Didn't work, try again", "They said no", "Pair again?",
    "Friend list is full",
    "PLAY", "Hop around together", "GIFT", "From your bag", "RACE",
    "Tournament events", "GYM", "You 2 + friend 1", "PHOTOS", "%u so far",
    "Friend needs update", "Both tap your Pokemon!", "High five!", "Pick a gift", "Your bag is empty",
    "Give it away?", "Waiting for them...", "%s sent you", "%s. Take it?", "Gift delivered!",
    "Not taken: back in your bag", "Got %s!", "%s wants to race", "%s wants a gym", "%s - go?",
    "Waiting for your friend...", "Your friend is busy", "Their Pokemon can't go now", "Your friend left", "Pick 1 from the farm",
    "Won together!", "Lost this time", "No photos yet", "Run!", "Catch!",
    "Dance!",
    "MEET", "Meet and mail", "Visit, card, gift", "Meet once to mail", "No friends yet",
    "SYNC NOW", "Syncing soon", "VISIT", "Send your partner", "POSTCARD",
    "A messenger takes it", "GIFT", "%u on the way", "Pick a messenger", "What to say?",
    "Pick a picture", "%s will take it", "Send it?", "Visit %s?", "Sent! Arrives at the next sync",
    "Too much mail, wait a bit", "Enough visits today", "From %s:", "%s sent you:", "%s's %s came to see you!",
    "A gift came back to your bag", "Tap to open",
    "Hello!", "Miss you!", "Let's play!", "See you tomorrow!", "Good morning!", "Sweet dreams!",
    "Thank you!", "You can do it!", "Happy birthday!", "Had a great day!", "Won at chess today!", "My Pokemon evolved!",
    "BACKUP", "SAVE NOW", "Save a new backup?", "Backup saved", "Backup failed",
    "REWARD", "+%u pts (%u today)", "Hockey +%u  Reward +%u",
    "Can't evolve while asleep", "Its next form is in the farm",
    "City updated", "City not found",
    "END POTION",
    "HIGH", "MEDIUM", "LOW",
    "%uh %umin to Lv.%u",
    "Set up WI-FI first",
    "Register 10 Pokemon of",
    "MINT",
    "One is already in the farm",
    "TRADE",
    "Swap a farm Pokemon",
    "%s wants to trade:",
    "Trade!",
    "You got %s!",
    "No trade this time",
    "%s has that one",
    "Pick a different one",
    "SHINY CANDY",
    "%s is shiny now!",
    "No shiny colours for it",
    "Invite over",  // S_G_INVITE
    "Ready to invite",  // S_G_READY
    "%s: by %u:00",  // S_G_WAIT_FMT
    "Waiting for %s",  // S_G_LATE_FMT
    "%s is staying",  // S_G_STAYING_FMT
    "%s said next time",  // S_G_DECLINED_FMT
    "Again in %u h",  // S_G_AGAIN_FMT
    "%s: on the way",  // S_G_TRAVEL_FMT
    "%s: %u h left",  // S_G_AT_FMT
    "%s is at %s's",  // S_G_AWAY_FMT
    "A whole day",  // S_G_STAY
    "A sleepover",  // S_G_NIGHT
    "A work day",  // S_G_WORK
    "Back today %u:00",  // S_G_TODAY_FMT
    "Back tomorrow %u:00",  // S_G_TOMORROW_FMT
    "Back in 2 days %u:00",  // S_G_LATER_FMT
    "From %u:00",  // S_G_FROM_FMT
    "Invite %s?",  // S_G_ASK_FMT
    "%s invites your Pokemon!",  // S_G_INVITED_FMT
    "Pick one",  // S_G_PICK
    "Next time",  // S_G_NEXT_TIME
    "Send %s to %s's?",  // S_G_GO_FMT
    "Pick a new companion",  // S_G_NEW_COMP
    "Need a farm companion",  // S_G_NEED_COMP
    "%s's %s came to stay!",  // S_GS_WELCOME
    "Bye!",  // S_GS_BYE
    "Waiting for a friend to play",  // S_GS_WAIT
    "I'm back!",  // S_GS_BACK
    "We scored %u goals!",  // S_GS_GOALS
    "We slept in little beds by a lamp.",  // S_GS_BEDS
    "We laid %u bricks!",  // S_GS_BRICKS
    "GO PLUS",  // S_HUB_PGO
    "Auto catch and spin",  // S_HUB_PGO_HINT
    "ON",  // S_PGO_ON
    "OFF",  // S_PGO_OFF
    "Switched off",  // S_PGO_ST_OFF
    "No SD card",  // S_PGO_ST_NO_SD
    "No secrets.csv on SD",  // S_PGO_ST_NO_SECRETS
    "Bluetooth failed",  // S_PGO_ST_FAILED
    "Paused for friends",  // S_PGO_ST_PAUSED
    "Waiting for phone",  // S_PGO_ST_WAITING
    "Pairing...",  // S_PGO_ST_HANDSHAKE
    "Connected",  // S_PGO_ST_CONNECTED
    "Caught %u Spun %u Fled %u",  // S_PGO_TODAY_FMT
    "Points %u/%u  Items %u/%u",  // S_PGO_PTS_FMT
    "Off in %u:%02u with no phone",  // S_PGO_IDLE_FMT
    "Uses more battery",  // S_PGO_BATTERY
    "GO Plus off: no phone",  // S_PGO_AUTO_OFF
    "GO Plus found %s!",  // S_PGO_ITEM_FMT
    "Let's go catch some!",  // S_SAY_PGO_HI
    "The bag is full!",  // S_SAY_PGO_BAG
    "No room for more!",  // S_SAY_PGO_BOX
    "Out of balls!",  // S_SAY_PGO_BALLS
    "Caught %u, spun %u!",  // S_SAY_PGO_AWAY_FMT
    "Steps +%u GO+ +%u Other +%u",  // S_BOOK_IN_PGO_FMT
  },
  // ---------------- ZH ----------------
  // Simplified Chinese. The specifiers go in the order of the English
  // row: T(id) is filled with varargs in a fixed order in each call. Everything must be in GB2312, which is what
  // the font carries (test/test_tools.py checks it).
  {
    "正在进化！", "好吃！", "它很喜欢！", "肚子饿了！", "该洗澡了！",
    "累坏了...", "好难过...", "有点胖了...", "是异色！！", "心情很好",
    "谢谢！农场见", "它离家出走了...", "拜拜！挥手告别...",

    "蛋", "传说之蛋！？", "稀有的蛋！", "摸摸蛋...", "动了！", "快孵出来了！",

    "图鉴 %u/1025",

    "%s%s Lv.%u",

    "放生%s？", "是", "否",

    "设置", "上滑：返回", "语言",

    "奖章！", "太棒了！", "连续 %u 天！",

    "连续 %u  最高 %u", "羁绊",

    "年龄 %lu 天", "点名字：改名",

    "能力", "力量", "耐力", "速度", "体重",

    "奖章 %d/%d", "点一下：返回",

    "名字：", "点一下：返回",

    "饱食", "心情", "精力", "清洁",

    "成长", "Lv.%u", "%u分钟后 Lv.%u", "进化", "最终形态",

    "可以进化了！", "全部40以上才能进化",

    "%u天%u小时后可进化", "照顾失误：%u",

    "声音开", "声音关",

    "进化！", "%s想去农场养老了", "%s觉得被冷落了...",

    "要进化吗？", "保持原样", "要送它去农场养老吗？", "去农场养老", "继续在一起",

    "选择你的初始宝可梦",

    "没有图片", "请放进SD卡",

    "生病了...",

    "收藏", "放生", "农场 %u", "农场还是空的", "换出来", "先把蛋孵出来",
    "去农场啦！",

    "需要SD卡",

    "关都", "城都", "丰缘", "神奥", "合众", "卡洛斯", "阿罗拉", "伽勒尔", "帕底亚",

    "商店  %ld分", "背包",
    "糖果", "药", "力量药剂", "速度药剂", "异色符",
    "普通蛋", "稀有蛋", "传说蛋",
    "买好了！", "积分不够", "没有了，去商店买", "用好了！", "已经满了", "没有生病",
    "下一颗蛋自动生效",
    "没有伙伴时才能孵", "没有伙伴", "选一颗蛋来孵", "去商店",

    "%u盘 赢%u盘", "+%ld分", "创纪录了！",

    "Wi-Fi", "手机连 TamaPoke", "打开 192.168.4.1", "Wi-Fi 已保存", "正在同步棋局...",
    "同步失败",

    "新年快乐！", "春节快乐！", "元宵节快乐！", "情人节快乐！",
    "复活节快乐！", "母亲节快乐！", "端午安康！", "父亲节快乐！",
    "加拿大国庆日快乐！", "中秋节快乐！", "感恩节快乐！", "万圣节快乐！",
    "圣诞快乐！", "%s 生日快乐！",

    "%s图鉴集齐！", "+%d分 送异色传说蛋", "异色传说蛋",

    "下雨真开心！", "讨厌下雨…", "下雪啦，好开心！", "好冷…", "晒太阳真舒服！",

    "今日步数 %lu",

    "回忆录", "回忆录 %d", "还没有回忆",

    "去农场养老了", "离家出走", "放生", "进了农场",

    "性格：乖巧", "性格：贪吃", "性格：爱玩", "性格：爱干净", "性格：懒洋洋",

    "早上好！", "有点困了…", "想吃树果…", "想洗澡…", "陪我玩嘛！",
    "好累呀…", "昨天赢了%u盘，好厉害！", "昨天下棋辛苦啦！", "最喜欢 %s 了！", "嗨！",
    "肚子咕咕叫…", "我们来玩吧！", "我爱干干净净的", "再躺一会儿…", "今天也很开心",

    "蝴蝶结", "小花", "棒球帽", "巫师帽", "礼帽", "皇冠",
    "饰品", "已拥有", "戴着", "戴上了", "摘下了",

    "%s来串门啦！",

    "还没有备份", "用这份备份覆盖现在的进度？", "正在恢复…",

    "好舒服～", "农场收获！", "+%u分",

    "嘿嘿～", "咯咯咯！", "哈哈哈，好痒！", "别闹啦！", "转圈圈～",

    "好吃！", "好开心！", "伸个懒腰～", "自己吃了药！",

    "进化药水", "现在用不上",

    "未解锁", "集齐上一地区蛋里能孵的宝可梦", "新地区解锁！",

    "精力消耗慢 %u%%", "心情消耗慢 %u%%", "生病几率低 %u%%",

    "%u月%u日", "周日", "周一", "周二", "周三", "周四", "周五", "周六",

    "统计", "养过的宝可梦", "图鉴登记", "异色", "已解锁地区", "集齐地区", "最长连续照顾", "获得奖章",
    "总步数", "下棋赚的积分", "农场",
    "点一下：查看",
    "立即同步", "没有新对局",
    "还能设置 chess.com 名字", "先在 Wi-Fi 里设置 chess.com 名字",
    "走满一万步！+10 分",
    "活动", "锦标赛", "赢了得Mega石", "在睡觉...", "右滑：返回",
    "Mega石", "超级%s%s", "它没有超级进化", "已经是超级形态", "超级进化！", "变回来了",
    "100米短跑", "跨栏", "50米游泳", "跳远", "跳高",
    "比速度", "比速度和弹跳", "比速度和耐力", "比力量和速度", "比力量",
    "点一下：开始", "开始！", "金牌！", "银牌", "铜牌",
    "获得Mega石！", "今天的Mega石已拿过", "%u.%u 秒", "%u.%02u 米", "对手：%s、%s", "太累了", "你",
    "电、格斗属性有加成", "格斗、虫属性有加成", "水、冰属性有加成", "格斗、飞行属性有加成",
    "飞行、超能力属性有加成", "你 +%u%%", "你 -%u%%",
    "草丛里有：",
    "手机步数配对码",
    "举重", "攀岩", "跳水", "速度滑冰",
    "火炬长跑", "越野障碍", "比力量", "比力量和速度",
    "比技巧", "比速度", "比耐力", "什么都比一点",
    "格斗、钢、岩石属性有加成", "岩石、地面、虫属性有加成", "水、超能力、飞行属性有加成", "冰、妖精属性有加成",
    "火、龙属性有加成", "恶、幽灵、毒属性有加成", "%u 公斤", "%u.%u 分",
    "%u:%02u", "道馆", "%s道馆", "徽章 %u/8",
    "联盟大赛", "冠军", "左右滑：换地区", "先集齐 8 枚徽章",
    "今天已经挑战过了", "先拿到上一枚徽章", "农场里要有 2 只宝可梦", "四天王",
    "冠军", "挑战", "再挑战", "选两只队友",
    "下一步", "排阵容", "点自己的宝可梦换人", "开始",
    "%s  第 %u/3 局", "赢了！", "输了", "点一下：继续",
    "获得%s！", "还得到：%s", "这次输了，明天再来", "你是冠军！",
    "联盟挑战结束，明天再来", "一般属性", "火属性", "水属性",
    "草属性", "电属性", "冰属性", "格斗属性",
    "毒属性", "地面属性", "飞行属性", "超能力属性",
    "虫属性", "岩石属性", "幽灵属性", "龙属性",
    "恶属性", "钢属性", "妖精属性",
    "已有 %u 枚徽章",
    "趣玩", "钓鱼、种果子、挖宝……", "趣玩  %ld分", "果园",
    "钓鱼", "挖矿", "寻宝", "要草、虫、地面、毒、妖精属性",
    "要水、冰、龙属性", "要岩石、钢、格斗、火属性", "要一般、飞行、电、超能力、幽灵、恶属性", "%u 只能去",
    "%u 分", "下棋赢了：好运翻倍！", "下了棋：收获多 1 个", "下盘棋会带来好运",
    "派谁去？", "出门寻宝去了", "还要 %u 分钟", "还要 %u 小时",
    "%u 块熟了", "回来了，快领取", "种下", "浇水",
    "收获", "浇过水了", "熟了！", "时间还没同步",
    "抛竿", "等鱼上钩……", "快点屏幕收竿！", "钓得好！",
    "只钓到一条小鱼", "开挖", "点石头把它敲开！", "出发",
    "1 小时后回来", "领取", "已经有宝可梦出门了", "收获",
    "力量果", "耐力果", "速度果", "金果",
    "鱼", "珍珠", "Mega石碎片", "水属性蛋",
    "化石蛋", "今天吃够了，只填饱肚子", "集齐 10 片自动变成 Mega石", "力量 +3",
    "耐力 +3", "速度 +3", "三项都 +3，好开心！", "好开心！",
    "好吃，吃得好饱！",
    "农场", "%u 只宝可梦", "恢复备份", "有 %u",
    "擅长：%s、%s", "HP %u  攻 %u  防 %u  速 %u", "力量 %u  耐力 %u  速度 %u", "试试换别的队友，",
    "或者吃果子练训练值", "徽章总数", "联盟冠军", "趣玩收获",
    "%u 小时", "%u 分钟",
    "花 %u 分购买？", "花 %u 分？",
    "积分本  %ld分", "本周", "下棋 +%u（赢 %u 盘）", "走路 +%u  其他 +%u", "商店 -%u  趣玩 -%u",
    "上周：赚 %u  花 %u", "积分大多来自下棋，加油！", "多下几盘棋，积分会更多", "上周积分", "下棋赚 %u 分，花了 %u 分",
    "冰球练习", "今天 %u 分钟，+%u 分", "今天 %u 分钟，今天的分已拿满",
    "好友", "两块板子放在一起", "正在等好友…", "还没有看到别人", "点一下成好友",
    "好友，已连上", "好友", "要重新配对", "离得远", "要更新",
    "%s的主人", "要成好友吗？", "想和你成好友", "等对面点\"是\"…",
    "两边一样才对", "和%s成好友了！", "没成功，再试一次", "对面说不要", "要重新配对吗？",
    "好友满了",
    "一起玩", "一起跳一跳", "送礼物", "背包里的东西", "一起比赛",
    "锦标赛的项目", "一起去道馆", "你出两只，好友出一只", "合照", "%u 次",
    "好友要更新", "两人一起点自己的宝可梦！", "击掌！", "挑一样礼物", "背包是空的",
    "要送出去吗？", "等对面收下…", "%s送你", "%s，收下吗？", "礼物送到了！",
    "对面没收，放回背包了", "收到%s！", "%s想一起比赛", "%s想一起去道馆", "%s，去吗？",
    "等好友…", "好友现在没空", "好友的宝可梦现在不能去", "好友走了", "农场里选1只",
    "一起赢了！", "这次输了", "还没有合照", "一起跑！", "传球！",
    "一起跳舞！",
    "见面", "见面、寄信", "串门、明信片、礼物", "见面一次后才能寄", "还没有好友",
    "立即收发", "马上收发", "去串门", "派伙伴过去", "寄明信片",
    "信使送过去", "寄礼物", "还有 %u 个在路上", "挑一个信使", "想说什么？",
    "挑一个小图", "%s来送", "寄出吗？", "去%s家串门吗？", "寄出了！下次收发时送到",
    "信太多了，等一会儿", "今天串门够多了", "%s寄来：", "%s送来：", "%s的%s来看你了！",
    "有个礼物回到背包了", "点一下打开",
    "你好呀！", "想你了！", "一起玩吧！", "明天见！", "早上好！", "好梦！",
    "谢谢你！", "加油！", "生日快乐！", "今天很开心！", "今天下棋赢了！", "我的宝可梦进化了！",
    "备份", "立即备份", "保存一份新的备份？", "备份好了", "备份失败",
    "家长加分", "+%u 分（今天已加 %u 分）", "冰球 +%u  家长 +%u",
    "睡着时不能进化", "进化形态在农场里",
    "城市已更新", "没查到这个城市",
    "耐力药剂",
    "大声", "中等", "小声",
    "%u小时%u分钟后 Lv.%u",
    "先设置 Wi-Fi",
    "登记上一地区的 10 只宝可梦",
    "薄荷",
    "农场里已经有一只了",
    "交换",
    "换一只农场宝可梦",
    "%s 想和你交换：",
    "交换！",
    "换到了 %s！",
    "这次没换成",
    "%s 已经有这种了",
    "换一只不一样的",
    "闪光糖",
    "%s 变成异色了！",
    "它没有异色的样子",
    "邀请做客",  // S_G_INVITE
    "可以邀请",  // S_G_READY
    "等%s答复 到%u点",  // S_G_WAIT_FMT
    "等%s的回信",  // S_G_LATE_FMT
    "%s在做客",  // S_G_STAYING_FMT
    "%s说下次吧",  // S_G_DECLINED_FMT
    "%u小时后可再邀请",  // S_G_AGAIN_FMT
    "%s在路上",  // S_G_TRAVEL_FMT
    "%s还剩%u小时",  // S_G_AT_FMT
    "%s在%s家做客",  // S_G_AWAY_FMT
    "常驻",  // S_G_STAY
    "过夜",  // S_G_NIGHT
    "上班",  // S_G_WORK
    "今天%u点回家",  // S_G_TODAY_FMT
    "明天%u点回家",  // S_G_TOMORROW_FMT
    "后天%u点回家",  // S_G_LATER_FMT
    "%u点起可邀请",  // S_G_FROM_FMT
    "邀请%s？",  // S_G_ASK_FMT
    "%s邀请你的宝可梦！",  // S_G_INVITED_FMT
    "选一只",  // S_G_PICK
    "下次吧",  // S_G_NEXT_TIME
    "让%s去%s家？",  // S_G_GO_FMT
    "选新伙伴",  // S_G_NEW_COMP
    "农场里没有能换上的伙伴",  // S_G_NEED_COMP
    "%s的%s来做客啦！",  // S_GS_WELCOME
    "再见啦！",  // S_GS_BYE
    "等伙伴一起玩",  // S_GS_WAIT
    "我回来啦！",  // S_GS_BACK
    "我们进了%u个球！",  // S_GS_GOALS
    "我们睡小床，床边亮着灯。",  // S_GS_BEDS
    "我们砌了%u块砖！",  // S_GS_BRICKS
    "GO PLUS",  // S_HUB_PGO
    nullptr,  // S_HUB_PGO_HINT (no glyphs in zhfont.h)
    "开",  // S_PGO_ON
    "关",  // S_PGO_OFF
    nullptr,  // S_PGO_ST_OFF (no glyphs in zhfont.h)
    "没有SD卡",  // S_PGO_ST_NO_SD
    "SD卡里没有secrets.csv",  // S_PGO_ST_NO_SECRETS
    nullptr,  // S_PGO_ST_FAILED (no glyphs in zhfont.h)
    nullptr,  // S_PGO_ST_PAUSED (no glyphs in zhfont.h)
    nullptr,  // S_PGO_ST_WAITING (no glyphs in zhfont.h)
    "正在配对…",  // S_PGO_ST_HANDSHAKE
    nullptr,  // S_PGO_ST_CONNECTED (no glyphs in zhfont.h)
    nullptr,  // S_PGO_TODAY_FMT (no glyphs in zhfont.h)
    "积分%u/%u 道具%u/%u",  // S_PGO_PTS_FMT
    nullptr,  // S_PGO_IDLE_FMT (no glyphs in zhfont.h)
    "更耗电",  // S_PGO_BATTERY
    nullptr,  // S_PGO_AUTO_OFF (no glyphs in zhfont.h)
    nullptr,  // S_PGO_ITEM_FMT (no glyphs in zhfont.h)
    nullptr,  // S_SAY_PGO_HI (no glyphs in zhfont.h)
    "背包满了！",  // S_SAY_PGO_BAG
    "放不下了！",  // S_SAY_PGO_BOX
    "没有球了！",  // S_SAY_PGO_BALLS
    nullptr,  // S_SAY_PGO_AWAY_FMT (no glyphs in zhfont.h)
    "步数+%u GO+ +%u 其他+%u",  // S_BOOK_IN_PGO_FMT
  },
  // The other languages: nullptr = not translated yet, T() gives the English.
  // The translations come from the 9-language version (before 0dce856) where
  // the English hasn't changed. Latin in CP437 (octal), JA and KO in UTF-8.
  // ---------------- ES ----------------
  {
    "Est\240 evolucionando!",  // S_EVOLVING
    "Nam nam!",  // S_EATING
    "Le gusta!",  // S_LIKES
    "Tiene hambre!",  // S_HUNGRY
    "Necesita un ba\244o!",  // S_NEEDS_BATH
    "Est\240 agotado...",  // S_EXHAUSTED
    "Est\240 triste...",  // S_SAD
    "Est\240 rellenito...",  // S_CHUBBY
    "Es SHINY!!",  // S_IS_SHINY
    "Est\240 feliz",  // S_HAPPY
    "GRACIAS! Nos vemos en la granja",  // S_FAREWELL
    "Se ha escapado...",  // S_RUNAWAY
    "Adi\242s! Se despide...",  // S_GOODBYE
    "HUEVO",  // S_EGG_HDR
    "Huevo legendario!?",  // S_EGG_LEGEND
    "Huevo raro!",  // S_EGG_RARE
    "Toca el huevo...",  // S_EGG_TOUCH
    "Se mueve!",  // S_EGG_MOVES
    "Est\240 a punto!",  // S_EGG_ALMOST
    "POK\220DEX %u/1025",  // S_POKEDEX_FMT
    "%s%s Nv.%u",  // S_NAME_FMT
    "Soltar a %s?",  // S_RELEASE_FMT
    "SI",  // S_YES
    "NO",  // S_NO
    "AJUSTES",  // S_SET_TIME
    "arriba: volver",  // S_CLOCK_CANCEL
    "Idioma",  // S_LANG_LABEL
    "MEDALLA!",  // S_MEDAL_BANNER
    "GENIAL!",  // S_GREAT
    "RACHA %u DIAS!",  // S_STREAK_DAYS_FMT
    "RACHA %u  rec %u",  // S_STREAK_FMT
    "VIN",  // S_VIN
    "EDAD %lu d\241as",  // S_INFO_FMT
    "toca el nombre: renombrar",  // S_RENAME_HINT
    "HABILIDAD",  // S_BATTLE
    "FUE",  // S_STAT_ATK
    "RES",  // S_STAT_DEF
    "VEL",  // S_STAT_SPE
    "PES",  // S_STAT_WGT
    "MEDALLAS %d/%d",  // S_MEDALS_FMT
    "toca: volver",  // S_BACK
    "NOMBRE:",  // S_NAME
    "toca: volver",  // S_DETAIL_BACK
    "COM",  // S_BAR_FOOD
    "FEL",  // S_BAR_JOY
    "ENE",  // S_BAR_ENE
    "LIM",  // S_BAR_HYG
    "PROGRESO",  // S_PROGRESS
    "Nv.%u",  // S_LVL_FMT
    "%u min para Nv.%u",  // S_NEXT_LVL_FMT
    "EVOLUCION",  // S_EVO_LABEL
    "Forma final",  // S_FINAL_FORM
    "Listo para evolucionar!",  // S_EVO_READY
    "Sube todo a 40 para evolucionar",  // S_EVO_BLOCKED
    "Evoluciona en %ud %uh",  // S_EVO_IN_FMT
    "Descuidos: %u",  // S_MISTAKES_FMT
    "SON ON",  // S_SND_ON
    "SON OFF",  // S_SND_OFF
    "EVOLUCIONAR",  // S_EVO_TAP
    "%s quiere jubilarse",  // S_FAREWELL_BTN
    "%s se siente abandonado...",  // S_RUNAWAY_BTN
    "Evolucionar?",  // S_EVO_Q
    "Mantener forma",  // S_EVO_KEEP
    "Jubilarse en la granja?",  // S_FAR_Q
    "A la granja",  // S_FAR_GO
    "Quedaros juntos",  // S_FAR_STAY
    "Elige tu inicial",  // S_CHOOSE_STARTER
    "Sin sprites",  // S_NO_SPRITES
    "C\240rgalos en la SD",  // S_LOAD_SPRITES
    "Est\240 enfermo...",  // S_SICK
    "Guardar",  // S_COLLECT
    "Soltar",  // S_RELEASE
    "GRANJA %u",  // S_FARM_FMT
    "Granja vac\241a",  // S_FARM_EMPTY
    "Cambiar",  // S_SWAP
    "Espera a que eclosione",  // S_HATCH_FIRST
    "A la granja!",  // S_TO_FARM
    "Necesita tarjeta SD",  // S_NEED_SD
    "KANTO",  // S_REGION_1
    "JOHTO",  // S_REGION_2
    "HOENN",  // S_REGION_3
    "SINNOH",  // S_REGION_4
    "TESELIA",  // S_REGION_5
    "KALOS",  // S_REGION_6
    "ALOLA",  // S_REGION_7
    "GALAR",  // S_REGION_8
    "PALDEA",  // S_REGION_9
    "TIENDA  %ld",  // S_SHOP_FMT
    "BOLSA",  // S_BAG
    "CARAMELO",  // S_ITEM_CANDY
    "MEDICINA",  // S_ITEM_MEDICINE
    "POCION FUE",  // S_ITEM_POTION_STR
    "POCION VEL",  // S_ITEM_POTION_SPD
    "AMULETO",  // S_ITEM_SHINY_CHARM
    "HUEVO",  // S_ITEM_EGG_COMMON
    "HUEVO RARO",  // S_ITEM_EGG_RARE
    "HUEVO LEYENDA",  // S_ITEM_EGG_LEGEND
    "Comprado!",  // S_BOUGHT
    "Faltan puntos",  // S_NO_POINTS
    "No quedan - tienda",  // S_NONE_LEFT
    "Hecho!",  // S_USED
    "Ya est\240 al m\240ximo",  // S_MAXED
    "Est\240 sano",  // S_NOT_SICK
    "Va al pr\242ximo huevo",  // S_CHARM_AUTO
    "Solo sin compa\244ero",  // S_EGG_NEED_EMPTY
    "Sin compa\244ero",  // S_NO_PARTNER
    "Elige un huevo",  // S_PICK_EGG
    "TIENDA",  // S_GO_SHOP
    "%u juegos %u ganados",  // S_REPORT_FMT
    "+%ld puntos",  // S_REPORT_PTS_FMT
    "Nuevo r\202cord!",  // S_REPORT_BEST
    "WI-FI",  // S_WIFI_SETUP
    "M\242vil: conecta a TamaPoke",  // S_WIFI_HINT1
    "abre 192.168.4.1",  // S_WIFI_HINT2
    "Wi-Fi guardado",  // S_WIFI_SAVED
    "Cargando ajedrez...",  // S_SYNCING
    "Sincro fallida",  // S_SYNC_FAIL
    "Feliz A\244o Nuevo!",  // S_HOL_NEWYEAR
    "Feliz A\244o Nuevo Lunar!",  // S_HOL_CNY
    "Fiesta de Faroles!",  // S_HOL_LANTERN
    "Feliz San Valent\241n!",  // S_HOL_VALENTINE
    "Felices Pascuas!",  // S_HOL_EASTER
    "Feliz D\241a de la Madre!",  // S_HOL_MOTHER
    "Fiesta del Barco Drag\242n!",  // S_HOL_DRAGONBOAT
    "Feliz D\241a del Padre!",  // S_HOL_FATHER
    "Feliz D\241a de Canad\240!",  // S_HOL_CANADA
    "Fiesta del Medio Oto\244o!",  // S_HOL_MIDAUTUMN
    "Acci\242n de Gracias!",  // S_HOL_THANKSGIVING
    "Feliz Halloween!",  // S_HOL_HALLOWEEN
    "Feliz Navidad!",  // S_HOL_CHRISTMAS
    "Feliz cumplea\244os, %s!",  // S_HOL_BIRTHDAY
    "DEX %s COMPLETA",  // S_REGION_DONE_FMT
    "+%d pts  Huevo shiny!",  // S_REGION_REWARD_FMT
    "LEYENDA SHINY",  // S_ITEM_EGG_REGION
    "Adora la lluvia!",  // S_WX_LIKE_RAIN
    "Odia la lluvia...",  // S_WX_HATE_RAIN
    "Nieve! Yupi!",  // S_WX_LIKE_SNOW
    "Brr... qu\202 fr\241o",  // S_WX_COLD
    "Qu\202 solecito!",  // S_WX_LIKE_SUN
    "PASOS HOY %lu",  // S_STEPS_FMT
    "ALBUM",  // S_ALBUM
    "ALBUM %d",  // S_ALBUM_FMT
    "A\243n sin recuerdos",  // S_ALBUM_EMPTY
    "Se jubil\242 en la granja",  // S_END_FAREWELL
    "Se escap\242",  // S_END_RUNAWAY
    "Liberado",  // S_END_RELEASE
    "A la granja",  // S_END_FARM
    "Tranquilo",  // S_NAT_EASY
    "Glot\242n",  // S_NAT_GLUTTON
    "Juguet\242n",  // S_NAT_PLAYFUL
    "Limpio",  // S_NAT_TIDY
    "Gandul",  // S_NAT_LAZY
    "Buenos d\241as!",  // S_SAY_MORNING
    "Tengo sue\244o...",  // S_SAY_NIGHT
    "Quiero una baya...",  // S_SAY_HUNGRY
    "Un ba\244ito?",  // S_SAY_DIRTY
    "Juega conmigo!",  // S_SAY_BORED
    "Qu\202 cansado...",  // S_SAY_TIRED
    "Ganaste %u partidas!",  // S_SAY_CHESS_WIN_FMT
    "Buenas partidas ayer!",  // S_SAY_CHESS_PLAYED
    "Te quiero, %s!",  // S_SAY_LOVE
    "Hola!",  // S_SAY_HI
    "Me ruge la tripa",  // S_SAY_GLUTTON
    "A jugar!",  // S_SAY_PLAYFUL
    "Me gusta ir limpio",  // S_SAY_TIDY
    "Cinco minutitos m\240s",  // S_SAY_LAZY
    "Qu\202 d\241a tan bonito",  // S_SAY_EASY
    "Lazo",  // S_ACC_BOW
    "Flor",  // S_ACC_FLOWER
    "Gorra",  // S_ACC_CAP
    "Gorro bruja",  // S_ACC_WITCH
    "Chistera",  // S_ACC_TOPHAT
    "Corona",  // S_ACC_CROWN
    "ACCESORIOS",  // S_ACCESSORIES
    "TUYO",  // S_OWNED
    "PUESTO",  // S_WEARING
    "Puesto!",  // S_PUT_ON
    "Quitado",  // S_TAKE_OFF
    "%s vino de visita!",  // S_VISIT_FMT
    "A\243n sin copia",  // S_NO_BACKUP
    "Restaurar la copia?",  // S_RESTORE_Q
    "Restaurando...",  // S_RESTORING
    "Qu\202 gustito~",  // S_SAY_STROKE
    "COSECHA GRANJA!",  // S_HARVEST
    "+%u pts",  // S_HARVEST_PTS_FMT
    "Jeje~",  // S_SAY_HEAD
    "Jijiji!",  // S_SAY_BELLY
    "Jaja, qu\202 cosquillas!",  // S_SAY_TICKLE
    "Eh, para ya!",  // S_SAY_ANNOYED
    "Yujuuu!",  // S_SAY_SPIN
    "Qu\202 rico!",  // S_SAY_YUM
    "Qu\202 guay!",  // S_SAY_FUN
    "*se estira*",  // S_SAY_STRETCH
    "Tom\202 mi medicina!",  // S_SAY_SELFMED
    "POCION EVO",  // S_ITEM_POTION_EVO
    "No hace falta",  // S_CANT_USE
    "BLOQUEADA",  // S_REGION_LOCKED
    "Registra cada Pok\202mon de huevo de",  // S_UNLOCK_HINT
    "NUEVA REGION!",  // S_REGION_UNLOCK
    "gasta %u%% menos energ\241a",  // S_FX_STA_FMT
    "pierde %u%% menos alegr\241a",  // S_FX_VIT_FMT
    "enferma %u%% menos",  // S_FX_RES_FMT
    "%u/%u",  // S_DATE_FMT
    "DOM",  // S_WD_0
    "LUN",  // S_WD_1
    "MAR",  // S_WD_2
    "MI\220",  // S_WD_3
    "JUE",  // S_WD_4
    "VIE",  // S_WD_5
    "SAB",  // S_WD_6
    "DATOS",  // S_STATS
    "Criados",  // S_ST_RAISED
    "Pok\202dex",  // S_ST_DEX
    "Shiny",  // S_ST_SHINY
    "Reg. abiertas",  // S_ST_UNLOCKED
    "Reg. completas",  // S_ST_DONE
    "Mejor racha",  // S_ST_STREAK
    "Medallas",  // S_ST_MEDALS
    "Pasos",  // S_ST_STEPS
    "Puntos ajedrez",  // S_ST_CHESS
    "Granja",  // S_ST_FARM
    "toca: abrir",  // S_TAP_OPEN
    "SINCRONIZAR",  // S_SYNC_NOW
    "No hay partidas",  // S_SYNC_NONE
    "y tu nombre de chess.com",  // S_WIFI_HINT3
    "Pon tu nombre chess.com en WI-FI",  // S_NEED_CHESS
    "10.000 pasos! +10 pts",  // S_SAY_STEP_BONUS
    "ACTIVIDADES",  // S_HUB_TITLE
    "TORNEO",  // S_HUB_SPORTS
    "Gana una megapiedra",  // S_HUB_SPORTS_HINT
    "Dormido...",  // S_ASLEEP
    "derecha: volver",  // S_SWIPE_R_BACK
    "MEGAPIEDRA",  // S_ITEM_MEGA_STONE
    "MEGA-%s%s",  // S_MEGA_NAME_FMT
    "Sin forma Mega",  // S_MEGA_NO_FORM
    "Ya es Mega",  // S_MEGA_ALREADY
    "MEGAEVOLUCION!",  // S_SAY_MEGA
    "Otra vez normal",  // S_SAY_MEGA_END
    "100m LISOS",  // S_EV_SPRINT
    "VALLAS",  // S_EV_HURDLES
    "50m NADO",  // S_EV_SWIM
    "SALTO LARGO",  // S_EV_LONGJUMP
    "SALTO ALTO",  // S_EV_HIGHJUMP
    "Pura velocidad",  // S_HOW_SPRINT
    "Velocidad y salto",  // S_HOW_HURDLES
    "Velocidad y aguante",  // S_HOW_SWIM
    "Fuerza y velocidad",  // S_HOW_LONGJUMP
    "Pura fuerza",  // S_HOW_HIGHJUMP
    "toca: empezar",  // S_TAP_START
    "YA!",  // S_GO
    "ORO!",  // S_GOLD
    "PLATA",  // S_SILVER
    "BRONCE",  // S_BRONZE
    "Megapiedra ganada!",  // S_GOT_STONE
    "Piedra de hoy ya ganada",  // S_STONE_TODAY
    "%u,%u s",  // S_SECS_FMT
    "%u,%02u m",  // S_METERS_FMT
    "vs %s y %s",  // S_VS_FMT
    "Muy cansado",  // S_TOO_TIRED
    "TU",  // S_YOU
    "Bonus: El\202ctrico, Lucha",  // S_BONUS_SPRINT
    "Bonus: Lucha, Bicho",  // S_BONUS_HURDLES
    "Bonus: Agua, Hielo",  // S_BONUS_SWIM
    "Bonus: Lucha, Volador",  // S_BONUS_LONGJUMP
    "Bonus: Volador, Ps\241quico",  // S_BONUS_HIGHJUMP
    "T\243 +%u%%",  // S_BONUS_UP_FMT
    "T\243 -%u%%",  // S_BONUS_DOWN_FMT
    "En la hierba: ",  // S_GRASS_FOUND
    "C\242digo pasos m\242vil",  // S_ST_PHONE
    "PESAS",  // S_EV_LIFT
    "ESCALADA",  // S_EV_CLIMB
    "TRAMPOLIN",  // S_EV_DIVE
    "PATINAJE",  // S_EV_SKATE
    "ANTORCHA",  // S_EV_TORCH
    "CROSS",  // S_EV_TRAIL
    "Pura fuerza",  // S_HOW_LIFT
    "Fuerza y velocidad",  // S_HOW_CLIMB
    "Pura t\202cnica",  // S_HOW_DIVE
    "Pura velocidad",  // S_HOW_SKATE
    "Puro aguante",  // S_HOW_TORCH
    "Un poco de todo",  // S_HOW_TRAIL
    "Bonus: Lucha, Acero, Roca",  // S_BONUS_LIFT
    "Bonus: Roca, Tierra, Bicho",  // S_BONUS_CLIMB
    "Bonus: Agua, Ps\241quico, Volador",  // S_BONUS_DIVE
    "Bonus: Hielo, Hada",  // S_BONUS_SKATE
    "Bonus: Fuego, Drag\242n",  // S_BONUS_TORCH
    "Bonus: Siniestro/Fantasma/Veneno",  // S_BONUS_TRAIL
    "%u kg",  // S_KG_FMT
    "%u,%u pts",  // S_PTS_FMT
    "%u:%02u",  // S_MINSEC_FMT
    "LIDERES",  // S_GYMS
    "LIDERES %s",  // S_GYMS_TITLE_FMT
    "Medallas %u/8",  // S_BADGES_FMT
    "LIGA",  // S_LEAGUE
    "CAMPEON",  // S_CHAMPION
    "desliza: regiones",  // S_GYMS_HINT
    "Gana antes las 8 medallas",  // S_LEAGUE_LOCKED
    "Ya lo intentaste hoy",  // S_GYM_TRIED
    "Gana la medalla anterior",  // S_GYM_NEED_BADGE
    "Necesitas 2 en granja",  // S_NEED_FARM2
    "Alto Mando",  // S_ELITE
    "Campe\242n",  // S_CHAMP_ROLE
    "RETAR",  // S_CHALLENGE
    "REVANCHA",  // S_REMATCH
    "ELIGE 2",  // S_PICK_TWO
    "SEGUIR",  // S_NEXT
    "EQUIPO",  // S_LINEUP
    "Toca el tuyo y cambia",  // S_LINEUP_HINT
    "EMPEZAR",  // S_START
    "%s  Ronda %u/3",  // S_ROUND_FMT
    "Has ganado!",  // S_ROUND_WON
    "Has perdido",  // S_ROUND_LOST
    "toca: seguir",  // S_TAP_NEXT
    "Ganaste: %s!",  // S_GOT_BADGE_FMT
    "Adem\240s: %s",  // S_ALSO_GOT_FMT
    "Perdiste. Vuelve ma\244ana",  // S_GYM_LOST
    "CAMPEON!",  // S_LEAGUE_WON
    "Fin de la Liga. Vuelve ma\244ana",  // S_LEAGUE_LOST
    "Normal",  // S_TY_NORMAL
    "Fuego",  // S_TY_FIRE
    "Agua",  // S_TY_WATER
    "Planta",  // S_TY_GRASS
    "El\202ctrico",  // S_TY_ELECTRIC
    "Hielo",  // S_TY_ICE
    "Lucha",  // S_TY_FIGHTING
    "Veneno",  // S_TY_POISON
    "Tierra",  // S_TY_GROUND
    "Volador",  // S_TY_FLYING
    "Ps\241quico",  // S_TY_PSYCHIC
    "Bicho",  // S_TY_BUG
    "Roca",  // S_TY_ROCK
    "Fantasma",  // S_TY_GHOST
    "Drag\242n",  // S_TY_DRAGON
    "Sinies.",  // S_TY_DARK
    "Acero",  // S_TY_STEEL
    "Hada",  // S_TY_FAIRY
    "%u medallas",  // S_BADGES_TOTAL_FMT
    "JUEGOS",  // S_HUB_FUN
    "Pesca, planta, cava...",  // S_HUB_FUN_HINT
    "JUEGOS  %ld",  // S_FUN_TITLE_FMT
    "HUERTO",  // S_FUN_GARDEN
    "PESCA",  // S_FUN_FISH
    "MINA",  // S_FUN_MINE
    "TESORO",  // S_FUN_QUEST
    "Planta Bicho Tierra Veneno Hada",  // S_NEED_GARDEN
    "Necesita Agua Hielo Drag\242n",  // S_NEED_FISH
    "Necesita Roca Acero Lucha Fuego",  // S_NEED_MINE
    "Normal Vol El\202c Ps\241q Fantasma Sinies.",  // S_NEED_QUEST
    "%u pueden ir",  // S_FUN_WHO_FMT
    "%u pts",  // S_PTS_COST_FMT
    "Ajedrez ganado: doble suerte!",  // S_LUCK_WON
    "Ajedrez jugado: +1 premio",  // S_LUCK_PLAYED
    "Juega al ajedrez: da suerte",  // S_LUCK_NONE
    "QUI\220N VA?",  // S_WHO_GOES
    "Buscando tesoros",  // S_AWAY
    "Faltan %u min",  // S_MIN_LEFT_FMT
    "Faltan %u h",  // S_HOURS_LEFT_FMT
    "%u listos",  // S_RIPE_FMT
    "Volvi\242! Recoge",  // S_QUEST_BACK
    "PLANTAR",  // S_PLANT
    "REGAR",  // S_WATER
    "COSECHA",  // S_REAP
    "Regado",  // S_WATERED
    "Maduro!",  // S_RIPE
    "Reloj sin ajustar",  // S_TIME_UNSET
    "LANZAR",  // S_CAST
    "Espera que pique...",  // S_WAIT_BITE
    "Ya! Toca!",  // S_BITE
    "Buena pesca!",  // S_GREAT_CATCH
    "Solo uno peque\244o",  // S_SMALL_CATCH
    "CAVAR",  // S_DIG
    "Toca la roca!",  // S_TAP_ROCK
    "SALIR",  // S_GO_OUT
    "Vuelve en 1 hora",  // S_BACK_IN_HOUR
    "RECOGER",  // S_CLAIM
    "Ya hay alguien fuera",  // S_QUEST_BUSY
    "Obtienes",  // S_LOOT
    "FRUTA FUE",  // S_ITEM_FRUIT_STA
    "FRUTA RES",  // S_ITEM_FRUIT_RES
    "FRUTA VEL",  // S_ITEM_FRUIT_VIT
    "FRUTA DORADA",  // S_ITEM_FRUIT_GOLD
    "PEZ",  // S_ITEM_FISH
    "PERLA",  // S_ITEM_PEARL
    "MEGAFRAGMENTO",  // S_ITEM_SHARD
    "HUEVO AGUA",  // S_ITEM_EGG_WATER
    "HUEVO FOSIL",  // S_ITEM_EGG_FOSSIL
    "Lleno por hoy: solo merienda",  // S_FRUIT_FULL
    "10 fragmentos = 1 megapiedra",  // S_SHARD_AUTO
    "FUE +3",  // S_FRUIT_STA_UP
    "RES +3",  // S_FRUIT_RES_UP
    "VEL +3",  // S_FRUIT_VIT_UP
    "Todo +3, qu\202 feliz!",  // S_FRUIT_GOLD_UP
    "Qu\202 feliz!",  // S_PEARL_HAPPY
    "Nam, qu\202 lleno!",  // S_FISH_YUM
    "GRANJA",  // S_HUB_FARM
    "%u Pok\202mon",  // S_FARM_SUB_FMT
    "RESTAURAR",  // S_RESTORE
    "x%u",  // S_OWN_FMT
    "Bueno en: %s, %s",  // S_GOOD_AT_FMT
    "PS %u  ATQ %u  DEF %u  VEL %u",  // S_BASE_FMT
    "FUE %u  RES %u  VEL %u",  // S_TRAIN_FMT
    "Prueba otros compa\244eros,",  // S_GYM_TIP1
    "o entrena con frutas",  // S_GYM_TIP2
    "Medallas",  // S_ST_BADGES
    "T\241tulos de Liga",  // S_ST_CHAMP
    "Hallazgos",  // S_ST_FUN
    "%u h",  // S_HOURS_FMT
    "%u min",  // S_MINS_FMT
    "Comprar: %u pts?",  // S_BUY_FOR_FMT
    "Gastar %u pts?",  // S_SPEND_Q_FMT
    "PUNTOS  %ld",  // S_BOOK_FMT
    "Esta semana",  // S_THIS_WEEK
    "Ajedrez +%u (gan\242 %u)",  // S_BOOK_CHESS_FMT
    "Pasos +%u  Otros +%u",  // S_BOOK_IN_FMT
    "Tienda -%u Juegos -%u",  // S_BOOK_OUT_FMT
    "Semana pasada: +%u  -%u",  // S_BOOK_LAST_FMT
    "Casi todo vino del ajedrez!",  // S_BOOK_CHESS_TOP
    "Juega al ajedrez y gana m\240s",  // S_BOOK_MORE_CHESS
    "TU SEMANA",  // S_WEEK_BANNER
    "Ajedrez +%u, gastado %u",  // S_WEEK_SUM_FMT
    "HOCKEY",  // S_HOCKEY_BANNER
    "%u min hoy, +%u pts",  // S_HOCKEY_FMT
    "%u min hoy (ya al m\240ximo)",  // S_HOCKEY_MAX_FMT
    "AMIGOS",  // S_HUB_LINK
    "Junta los TamaPoke",  // S_HUB_LINK_HINT
    "Buscando amigos...",  // S_LINK_WAITING
    "A\243n no hay nadie",  // S_LINK_NOBODY
    "Toca: ser amigos",  // S_LINK_TAP
    "Amigo, conectado",  // S_LINK_FRIEND_OK
    "Amigo",  // S_LINK_FRIEND
    "Reconectar",  // S_LINK_REPAIR
    "Muy lejos",  // S_LINK_FAR
    "Debe actualizar",  // S_LINK_UPDATE
    "Due\244o de %s",  // S_LINK_ASK_FMT
    "Ser amigos?",  // S_LINK_ASK2
    "quiere ser tu amigo",  // S_LINK_ASKED2
    "Esperando un SI...",  // S_LINK_WAIT_YES
    "Igual en los dos?",  // S_LINK_CODE_HINT
    "Ya eres amigo de %s!",  // S_LINK_DONE_FMT
    "No sali\242, prueba otra vez",  // S_LINK_FAIL
    "Dijo que no",  // S_LINK_SAID_NO
    "Reconectar?",  // S_LINK_REPAIR_Q
    "Lista de amigos llena",  // S_LINK_FULL
    "JUGAR",  // S_FR_PLAY
    "Saltad juntos",  // S_FR_PLAY_SUB
    "REGALO",  // S_FR_GIFT
    "De tu bolsa",  // S_FR_GIFT_SUB
    "CARRERA",  // S_FR_RACE
    "Pruebas del torneo",  // S_FR_RACE_SUB
    "LIDER",  // S_FR_GYM
    "T\243 2 + amigo 1",  // S_FR_GYM_SUB
    "FOTOS",  // S_FR_PHOTO
    "Llevas %u",  // S_FR_PHOTO_SUB_FMT
    "Amigo debe actualizar",  // S_FR_OLD
    "Tocad cada uno su Pok\202mon!",  // S_FR_HIFIVE_HINT
    "Ch\242cala!",  // S_FR_HIFIVE
    "Elige regalo",  // S_FR_GIFT_PICK
    "Tu bolsa est\240 vac\241a",  // S_FR_GIFT_EMPTY
    "Regalarlo?",  // S_FR_GIFT_Q
    "Esperando al otro...",  // S_FR_GIFT_WAIT
    "%s te manda",  // S_FR_GIFT_IN_FMT
    "%s. Lo aceptas?",  // S_FR_GIFT_IN2_FMT
    "Regalo entregado!",  // S_FR_GIFT_SENT
    "No aceptado: vuelve a tu bolsa",  // S_FR_GIFT_BACK
    "Tienes %s!",  // S_FR_GIFT_GOT_FMT
    "%s quiere competir",  // S_FR_RACE_IN_FMT
    "%s va al gimnasio",  // S_FR_GYM_IN_FMT
    "%s - vamos?",  // S_FR_GO_Q_FMT
    "Esperando a tu amigo...",  // S_FR_WAIT_FRIEND
    "Tu amigo est\240 ocupado",  // S_FR_BUSY
    "Su Pok\202mon no puede ir ahora",  // S_FR_CANT
    "Tu amigo se ha ido",  // S_FR_GONE
    "Elige 1 de la granja",  // S_PICK_ONE
    "Ganamos juntos!",  // S_FR_WON
    "Esta vez no",  // S_FR_LOST
    "A\243n no hay fotos",  // S_FR_NO_PHOTOS
    "Corred!",  // S_FR_RUN
    "Atrapa!",  // S_FR_CATCH
    "Bailad!",  // S_FR_DANCE
    "QUEDAR",  // S_LINK_TITLE
    "Quedar y correo",  // S_HUB_FRIENDS_SUB
    "Visita/postal/regalo",  // S_ML_READY
    "Antes quedad una vez",  // S_ML_NEED_MEET
    "A\243n no hay amigos",  // S_ML_NO_FRIENDS
    "SINCRONIZAR",  // S_ML_SYNC
    "Sincro en breve",  // S_ML_SYNCING
    "VISITAR",  // S_ML_VISIT
    "Env\241a a tu compa\244ero",  // S_ML_VISIT_SUB
    "POSTAL",  // S_ML_CARD
    "Un mensajero la lleva",  // S_ML_CARD_SUB
    "REGALO",  // S_ML_GIFT
    "%u en camino",  // S_ML_ONWAY_FMT
    "Elige un mensajero",  // S_ML_PICK_MSGR
    "Qu\202 le dices?",  // S_ML_PICK_PHRASE
    "Elige un dibujo",  // S_ML_PICK_STICKER
    "%s hace el env\241o",  // S_ML_CARRIES_FMT
    "Enviar?",  // S_ML_SEND_Q
    "Visita a %s?",  // S_ML_VISIT_Q_FMT
    "Enviado! Llega en la pr\242xima sincro",  // S_ML_SENT
    "Mucho correo, espera un poco",  // S_ML_FULL
    "Hoy no m\240s visitas",  // S_ML_LIMIT
    "De %s:",  // S_ML_FROM_CARD_FMT
    "%s te manda:",  // S_ML_FROM_GIFT_FMT
    "%s manda a %s a verte!",  // S_ML_VISITED_FMT
    "Un regalo volvi\242 a tu bolsa",  // S_ML_BACK
    "Toca: abrir",  // S_ML_TAP
    "Hola!",  // S_PH_HELLO
    "Te extra\244o!",  // S_PH_MISS
    "A jugar!",  // S_PH_PLAY
    "Hasta ma\244ana!",  // S_PH_TOMORROW
    "Buenos d\241as!",  // S_PH_MORNING
    "Dulces sue\244os!",  // S_PH_DREAMS
    "Gracias!",  // S_PH_THANKS
    "T\243 puedes!",  // S_PH_CHEER
    "Feliz cumplea\244os!",  // S_PH_BIRTHDAY
    "Hoy fue genial!",  // S_PH_HAPPY
    "Hoy gan\202 al ajedrez!",  // S_PH_CHESS
    "Mi Pok\202mon evolucion\242!",  // S_PH_EVOLVED
    "COPIA",  // S_BACKUP
    "GUARDAR",  // S_BK_SAVE
    "Guardar copia nueva?",  // S_BK_SAVE_Q
    "Copia guardada",  // S_BK_SAVED
    "Copia fallida",  // S_BK_FAIL
    "PREMIO",  // S_REWARD_BANNER
    "+%u pts (%u hoy)",  // S_REWARD_FMT
    "Hockey +%u  Premio +%u",  // S_BOOK_EXTRA_FMT
    "Dormido no puede evolucionar",  // S_EVO_ASLEEP
    "Su evoluci\242n est\240 en la granja",  // S_EVO_FARM
    "Ciudad guardada",  // S_PLACE_OK
    "Ciudad no hallada",  // S_PLACE_BAD
    "POCION RES",  // S_ITEM_POTION_END
    "ALTO",  // S_VOL_HIGH
    "MEDIO",  // S_VOL_MED
    "BAJO",  // S_VOL_LOW
    "%uh %umin para Nv.%u",  // S_NEXT_LVL_H_FMT
    "Pon antes el WI-FI",  // S_ML_NO_WIFI
    "Registra 10 Pok\202mon de",  // S_UNLOCK_EASY_HINT
    "MENTA",  // S_ITEM_MINT
    "Ya hay uno en la granja",  // S_FARM_HAS_ONE
    "CAMBIAR",  // S_FR_TRADE
    "Cambia un Pok\202mon",  // S_FR_TRADE_SUB
    "%s quiere cambiar:",  // S_FR_TRADE_IN_FMT
    "Cambiar!",  // S_FR_TRADE_GO
    "Ya tienes a %s!",  // S_FR_TRADE_GOT_FMT
    "Esta vez no hubo cambio",  // S_FR_TRADE_NO
    "%s ya tiene uno",  // S_FR_TRADE_HAS_FMT
    "Elige otro distinto",  // S_FR_TRADE_SAME
    "CARAMELO SHINY",  // S_ITEM_SHINY_CANDY
    "%s ya es shiny!",  // S_SHINY_NOW_FMT
    "No tiene colores shiny",  // S_NO_SHINY_ART
    "Invitar a casa",  // S_G_INVITE
    "Puedes invitar",  // S_G_READY
    "%s: hasta %u:00",  // S_G_WAIT_FMT
    "Esperando a %s",  // S_G_LATE_FMT
    "%s de visita",  // S_G_STAYING_FMT
    "%s: otro d\241a",  // S_G_DECLINED_FMT
    "Otra vez en %u h",  // S_G_AGAIN_FMT
    "%s va en camino",  // S_G_TRAVEL_FMT
    "%s: quedan %u h",  // S_G_AT_FMT
    "%s est\240 con %s",  // S_G_AWAY_FMT
    "Un d\241a entero",  // S_G_STAY
    "Una pijamada",  // S_G_NIGHT
    "Un d\241a de trabajo",  // S_G_WORK
    "Vuelve hoy, %u:00",  // S_G_TODAY_FMT
    "Vuelve ma\244ana, %u:00",  // S_G_TOMORROW_FMT
    "Vuelve en dos d\241as a las %u:00",  // S_G_LATER_FMT
    "Desde las %u:00",  // S_G_FROM_FMT
    "\250Invitar a %s?",  // S_G_ASK_FMT
    "\255%s invita a tu Pok\202mon!",  // S_G_INVITED_FMT
    "Elegir uno",  // S_G_PICK
    "Otro d\241a",  // S_G_NEXT_TIME
    "\250%s con %s?",  // S_G_GO_FMT
    "Elige otro compa\244ero",  // S_G_NEW_COMP
    "Falta uno en la granja",  // S_G_NEED_COMP
    "\255De %s viene %s de visita!",  // S_GS_WELCOME
    "\255Adi\242s!",  // S_GS_BYE
    "Espero a un amigo para jugar",  // S_GS_WAIT
    "\255Ya volv\241!",  // S_GS_BACK
    "\255Marcamos %u goles!",  // S_GS_GOALS
    "Dormimos en camitas con luz.",  // S_GS_BEDS
    "\255Pusimos %u ladrillos!",  // S_GS_BRICKS
    "GO PLUS",  // S_HUB_PGO
    "Captura y gira solo",  // S_HUB_PGO_HINT
    "ON",  // S_PGO_ON
    "OFF",  // S_PGO_OFF
    "Apagado",  // S_PGO_ST_OFF
    "Sin tarjeta SD",  // S_PGO_ST_NO_SD
    "Falta secrets.csv",  // S_PGO_ST_NO_SECRETS
    "Fall\242 el Bluetooth",  // S_PGO_ST_FAILED
    "En pausa (amigos)",  // S_PGO_ST_PAUSED
    "Esperando al m\242vil",  // S_PGO_ST_WAITING
    "Emparejando...",  // S_PGO_ST_HANDSHAKE
    "Conectado",  // S_PGO_ST_CONNECTED
    "Capt %u Giros %u Huyen %u",  // S_PGO_TODAY_FMT
    "Puntos %u/%u  Objetos %u/%u",  // S_PGO_PTS_FMT
    "Se apaga en %u:%02u",  // S_PGO_IDLE_FMT
    "Gasta m\240s bater\241a",  // S_PGO_BATTERY
    "GO Plus apagado: sin m\242vil",  // S_PGO_AUTO_OFF
    "GO Plus trajo %s!",  // S_PGO_ITEM_FMT
    "Vamos a cazar!",  // S_SAY_PGO_HI
    "La mochila est\240 llena!",  // S_SAY_PGO_BAG
    "No caben m\240s!",  // S_SAY_PGO_BOX
    "No quedan bolas!",  // S_SAY_PGO_BALLS
    "Atrap\242 %u, gir\242 %u!",  // S_SAY_PGO_AWAY_FMT
    "Pasos +%u GO+ +%u Otros +%u",  // S_BOOK_IN_PGO_FMT
  },
  // ---------------- FR ----------------
  {
    "Il \202volue!",  // S_EVOLVING
    "Miam miam!",  // S_EATING
    "Il aime \207a!",  // S_LIKES
    "Il a faim!",  // S_HUNGRY
    "Besoin d'un bain!",  // S_NEEDS_BATH
    "\220puis\202...",  // S_EXHAUSTED
    "Triste...",  // S_SAD
    "Un peu rond...",  // S_CHUBBY
    "C'est SHINY!!",  // S_IS_SHINY
    "Il est content",  // S_HAPPY
    "MERCI! On se voit \205 la ferme",  // S_FAREWELL
    "Il s'est enfui...",  // S_RUNAWAY
    "Au revoir!",  // S_GOODBYE
    "OEUF",  // S_EGG_HDR
    "Oeuf l\202gendaire!?",  // S_EGG_LEGEND
    "Oeuf rare!",  // S_EGG_RARE
    "Touche l'oeuf...",  // S_EGG_TOUCH
    "Il bouge!",  // S_EGG_MOVES
    "Presque l\205!",  // S_EGG_ALMOST
    "POK\220DEX %u/1025",  // S_POKEDEX_FMT
    "%s%s Niv.%u",  // S_NAME_FMT
    "Rel\203cher %s?",  // S_RELEASE_FMT
    "OUI",  // S_YES
    "NON",  // S_NO
    "R\220GLAGES",  // S_SET_TIME
    "haut: retour",  // S_CLOCK_CANCEL
    "Langue",  // S_LANG_LABEL
    "M\220DAILLE!",  // S_MEDAL_BANNER
    "SUPER!",  // S_GREAT
    "S\220RIE %u JOURS!",  // S_STREAK_DAYS_FMT
    "S\220RIE %u  rec %u",  // S_STREAK_FMT
    "LIEN",  // S_VIN
    "AGE %lu jours",  // S_INFO_FMT
    "touche le nom: renommer",  // S_RENAME_HINT
    "APTITUDES",  // S_BATTLE
    "FOR",  // S_STAT_ATK
    "END",  // S_STAT_DEF
    "VIT",  // S_STAT_SPE
    "PDS",  // S_STAT_WGT
    "M\220DAILLES %d/%d",  // S_MEDALS_FMT
    "touche: retour",  // S_BACK
    "NOM:",  // S_NAME
    "tape: retour",  // S_DETAIL_BACK
    "NOUR",  // S_BAR_FOOD
    "JOIE",  // S_BAR_JOY
    "ENE",  // S_BAR_ENE
    "HYG",  // S_BAR_HYG
    "PROGRES",  // S_PROGRESS
    "Niv.%u",  // S_LVL_FMT
    "%u min pour Niv.%u",  // S_NEXT_LVL_FMT
    "\220VOLUTION",  // S_EVO_LABEL
    "Forme finale",  // S_FINAL_FORM
    "Pr\210t \205 \202voluer!",  // S_EVO_READY
    "Tout \205 40 pour \202voluer",  // S_EVO_BLOCKED
    "\220volue dans %uj %uh",  // S_EVO_IN_FMT
    "N\202gligences: %u",  // S_MISTAKES_FMT
    "SON ON",  // S_SND_ON
    "SON OFF",  // S_SND_OFF
    "\220VOLUER",  // S_EVO_TAP
    "%s veut se reposer",  // S_FAREWELL_BTN
    "%s se sent abandonn\202...",  // S_RUNAWAY_BTN
    "\220voluer?",  // S_EVO_Q
    "Garder forme",  // S_EVO_KEEP
    "Partir \205 la ferme?",  // S_FAR_Q
    "A la ferme",  // S_FAR_GO
    "Rester ensemble",  // S_FAR_STAY
    "Choisis ton starter",  // S_CHOOSE_STARTER
    "Pas de sprites",  // S_NO_SPRITES
    "Charge-les sur la SD",  // S_LOAD_SPRITES
    "Malade...",  // S_SICK
    "Garder",  // S_COLLECT
    "Rel\203cher",  // S_RELEASE
    "FERME %u",  // S_FARM_FMT
    "Ferme vide",  // S_FARM_EMPTY
    "\220changer",  // S_SWAP
    "Fais \202clore l'oeuf",  // S_HATCH_FIRST
    "Direction la ferme!",  // S_TO_FARM
    "Il faut une carte SD",  // S_NEED_SD
    "KANTO",  // S_REGION_1
    "JOHTO",  // S_REGION_2
    "HOENN",  // S_REGION_3
    "SINNOH",  // S_REGION_4
    "UNYS",  // S_REGION_5
    "KALOS",  // S_REGION_6
    "ALOLA",  // S_REGION_7
    "GALAR",  // S_REGION_8
    "PALDEA",  // S_REGION_9
    "MAGASIN  %ld",  // S_SHOP_FMT
    "SAC",  // S_BAG
    "BONBON",  // S_ITEM_CANDY
    "M\220DICAMENT",  // S_ITEM_MEDICINE
    "POTION FORCE",  // S_ITEM_POTION_STR
    "POTION VIT.",  // S_ITEM_POTION_SPD
    "CHARME",  // S_ITEM_SHINY_CHARM
    "OEUF",  // S_ITEM_EGG_COMMON
    "OEUF RARE",  // S_ITEM_EGG_RARE
    "OEUF L\220GENDE",  // S_ITEM_EGG_LEGEND
    "Achet\202!",  // S_BOUGHT
    "Pas assez de points",  // S_NO_POINTS
    "Plus rien - magasin",  // S_NONE_LEFT
    "Utilis\202!",  // S_USED
    "D\202j\205 au max",  // S_MAXED
    "Pas malade",  // S_NOT_SICK
    "Sur le prochain oeuf",  // S_CHARM_AUTO
    "Seulement sans partenaire",  // S_EGG_NEED_EMPTY
    "Aucun Pok\202mon",  // S_NO_PARTNER
    "Prends un oeuf",  // S_PICK_EGG
    "MAGASIN",  // S_GO_SHOP
    "%u jou\202es %u gagn\202es",  // S_REPORT_FMT
    "+%ld points",  // S_REPORT_PTS_FMT
    "Record battu!",  // S_REPORT_BEST
    "WI-FI",  // S_WIFI_SETUP
    "Mobile: rejoins TamaPoke",  // S_WIFI_HINT1
    "ouvre 192.168.4.1",  // S_WIFI_HINT2
    "Wi-Fi sauv\202",  // S_WIFI_SAVED
    "Synchro \202checs...",  // S_SYNCING
    "Synchro rat\202e",  // S_SYNC_FAIL
    "Bonne ann\202e!",  // S_HOL_NEWYEAR
    "Bon Nouvel An chinois!",  // S_HOL_CNY
    "F\210te des lanternes!",  // S_HOL_LANTERN
    "Bonne Saint-Valentin!",  // S_HOL_VALENTINE
    "Joyeuses P\203ques!",  // S_HOL_EASTER
    "Bonne f\210te des mamans!",  // S_HOL_MOTHER
    "F\210te des bateaux-dragons!",  // S_HOL_DRAGONBOAT
    "Bonne f\210te des papas!",  // S_HOL_FATHER
    "Bonne f\210te du Canada!",  // S_HOL_CANADA
    "F\210te de la mi-automne!",  // S_HOL_MIDAUTUMN
    "Bonne Action de gr\203ce!",  // S_HOL_THANKSGIVING
    "Joyeux Halloween!",  // S_HOL_HALLOWEEN
    "Joyeux No\211l!",  // S_HOL_CHRISTMAS
    "Bon anniversaire %s!",  // S_HOL_BIRTHDAY
    "DEX %s COMPLET!",  // S_REGION_DONE_FMT
    "+%d pts  Oeuf shiny!",  // S_REGION_REWARD_FMT
    "L\220GENDE SHINY",  // S_ITEM_EGG_REGION
    "Adore la pluie!",  // S_WX_LIKE_RAIN
    "D\202teste la pluie...",  // S_WX_HATE_RAIN
    "Neige! Youpi!",  // S_WX_LIKE_SNOW
    "Brr... trop froid",  // S_WX_COLD
    "Quel beau soleil!",  // S_WX_LIKE_SUN
    "PAS DU JOUR %lu",  // S_STEPS_FMT
    "ALBUM",  // S_ALBUM
    "ALBUM %d",  // S_ALBUM_FMT
    "Aucun souvenir",  // S_ALBUM_EMPTY
    "Retraite \205 la ferme",  // S_END_FAREWELL
    "S'est enfui",  // S_END_RUNAWAY
    "Rel\203ch\202",  // S_END_RELEASE
    "A la ferme",  // S_END_FARM
    "Tranquille",  // S_NAT_EASY
    "Gourmand",  // S_NAT_GLUTTON
    "Joueur",  // S_NAT_PLAYFUL
    "Propre",  // S_NAT_TIDY
    "Dormeur",  // S_NAT_LAZY
    "Bonjour!",  // S_SAY_MORNING
    "J'ai sommeil...",  // S_SAY_NIGHT
    "Je veux une baie...",  // S_SAY_HUNGRY
    "Un bain?",  // S_SAY_DIRTY
    "Joue avec moi!",  // S_SAY_BORED
    "Si fatigu\202...",  // S_SAY_TIRED
    "Tu as gagn\202 %u fois!",  // S_SAY_CHESS_WIN_FMT
    "Belles parties hier!",  // S_SAY_CHESS_PLAYED
    "Je t'aime, %s!",  // S_SAY_LOVE
    "Salut!",  // S_SAY_HI
    "Mon ventre grogne",  // S_SAY_GLUTTON
    "On joue!",  // S_SAY_PLAYFUL
    "J'aime \210tre propre",  // S_SAY_TIDY
    "Encore cinq minutes",  // S_SAY_LAZY
    "Quel beau jour",  // S_SAY_EASY
    "Noeud",  // S_ACC_BOW
    "Fleur",  // S_ACC_FLOWER
    "Casq.",  // S_ACC_CAP
    "Ch. sorci\212re",  // S_ACC_WITCH
    "Haut-forme",  // S_ACC_TOPHAT
    "Couronne",  // S_ACC_CROWN
    "ACCESSOIRES",  // S_ACCESSORIES
    "ACHET\220",  // S_OWNED
    "PORT\220",  // S_WEARING
    "\220quip\202!",  // S_PUT_ON
    "Enlev\202",  // S_TAKE_OFF
    "%s vient te voir!",  // S_VISIT_FMT
    "Pas de copie",  // S_NO_BACKUP
    "Restaurer cette copie?",  // S_RESTORE_Q
    "Restauration...",  // S_RESTORING
    "C'est doux~",  // S_SAY_STROKE
    "FERME: R\220COLTE!",  // S_HARVEST
    "+%u pts",  // S_HARVEST_PTS_FMT
    "H\202h\202~",  // S_SAY_HEAD
    "Hihi hihi!",  // S_SAY_BELLY
    "Haha, \207a chatouille!",  // S_SAY_TICKLE
    "H\202, arr\210te!",  // S_SAY_ANNOYED
    "Youpiii!",  // S_SAY_SPIN
    "Trop bon!",  // S_SAY_YUM
    "Trop cool!",  // S_SAY_FUN
    "*s'\202tire*",  // S_SAY_STRETCH
    "J'ai pris mon rem\212de!",  // S_SAY_SELFMED
    "POTION \220VO",  // S_ITEM_POTION_EVO
    "Pas n\202cessaire",  // S_CANT_USE
    "BLOQU\220",  // S_REGION_LOCKED
    "Enregistre chaque Pok\202mon d'oeuf de",  // S_UNLOCK_HINT
    "R\220GION OUVERTE",  // S_REGION_UNLOCK
    "\202nergie baisse %u%% moins vite",  // S_FX_STA_FMT
    "joie baisse %u%% moins vite",  // S_FX_VIT_FMT
    "%u%% moins de maladies",  // S_FX_RES_FMT
    "%u/%u",  // S_DATE_FMT
    "DIM",  // S_WD_0
    "LUN",  // S_WD_1
    "MAR",  // S_WD_2
    "MER",  // S_WD_3
    "JEU",  // S_WD_4
    "VEN",  // S_WD_5
    "SAM",  // S_WD_6
    "STATS",  // S_STATS
    "\220lev\202s",  // S_ST_RAISED
    "Pok\202dex",  // S_ST_DEX
    "Shiny",  // S_ST_SHINY
    "R\202gions libres",  // S_ST_UNLOCKED
    "R\202gions finies",  // S_ST_DONE
    "S\202rie record",  // S_ST_STREAK
    "M\202dailles",  // S_ST_MEDALS
    "Pas",  // S_ST_STEPS
    "Points \202checs",  // S_ST_CHESS
    "Ferme",  // S_ST_FARM
    "tape: ouvrir",  // S_TAP_OPEN
    "SYNCHRO",  // S_SYNC_NOW
    "Rien de nouveau",  // S_SYNC_NONE
    "et ton pseudo chess.com",  // S_WIFI_HINT3
    "Pseudo chess.com: va dans WI-FI",  // S_NEED_CHESS
    "10 000 pas! +10 pts",  // S_SAY_STEP_BONUS
    "ACTIVIT\220S",  // S_HUB_TITLE
    "TOURNOI",  // S_HUB_SPORTS
    "Gagne une M\202ga-Gemme",  // S_HUB_SPORTS_HINT
    "Il dort...",  // S_ASLEEP
    "glisse droite: retour",  // S_SWIPE_R_BACK
    "M\220GA-GEMME",  // S_ITEM_MEGA_STONE
    "M\220GA-%s%s",  // S_MEGA_NAME_FMT
    "Pas de M\202ga",  // S_MEGA_NO_FORM
    "D\202j\205 M\202ga",  // S_MEGA_ALREADY
    "M\220GA-\220VOLUTION!",  // S_SAY_MEGA
    "Redevenu normal",  // S_SAY_MEGA_END
    "100m SPRINT",  // S_EV_SPRINT
    "HAIES",  // S_EV_HURDLES
    "50m NAGE",  // S_EV_SWIM
    "SAUT LONG",  // S_EV_LONGJUMP
    "SAUT HAUT",  // S_EV_HIGHJUMP
    "Vitesse d'abord",  // S_HOW_SPRINT
    "Vitesse et saut",  // S_HOW_HURDLES
    "Vitesse et endurance",  // S_HOW_SWIM
    "Force et vitesse",  // S_HOW_LONGJUMP
    "Force d'abord",  // S_HOW_HIGHJUMP
    "touche: jouer",  // S_TAP_START
    "ALLEZ!",  // S_GO
    "OR!",  // S_GOLD
    "ARGENT",  // S_SILVER
    "BRONZE",  // S_BRONZE
    "M\202ga-Gemme gagn\202e!",  // S_GOT_STONE
    "Gemme du jour d\202j\205 gagn\202e",  // S_STONE_TODAY
    "%u,%u s",  // S_SECS_FMT
    "%u,%02u m",  // S_METERS_FMT
    "vs %s et %s",  // S_VS_FMT
    "Trop fatigu\202",  // S_TOO_TIRED
    "TOI",  // S_YOU
    "Bonus: \220lectrik, Combat",  // S_BONUS_SPRINT
    "Bonus: Combat, Insecte",  // S_BONUS_HURDLES
    "Bonus: Eau, Glace",  // S_BONUS_SWIM
    "Bonus: Combat, Vol",  // S_BONUS_LONGJUMP
    "Bonus: Vol, Psy",  // S_BONUS_HIGHJUMP
    "Toi +%u%%",  // S_BONUS_UP_FMT
    "Toi -%u%%",  // S_BONUS_DOWN_FMT
    "Dans l'herbe: ",  // S_GRASS_FOUND
    "Code pas du mobile",  // S_ST_PHONE
    "HALTERES",  // S_EV_LIFT
    "ESCALADE",  // S_EV_CLIMB
    "PLONGEON",  // S_EV_DIVE
    "PATINAGE",  // S_EV_SKATE
    "FLAMBEAU",  // S_EV_TORCH
    "CROSS",  // S_EV_TRAIL
    "Force d'abord",  // S_HOW_LIFT
    "Force et vitesse",  // S_HOW_CLIMB
    "Technique d'abord",  // S_HOW_DIVE
    "Vitesse d'abord",  // S_HOW_SKATE
    "Endurance d'abord",  // S_HOW_TORCH
    "Un peu de tout",  // S_HOW_TRAIL
    "Bonus: Combat, Acier, Roche",  // S_BONUS_LIFT
    "Bonus: Roche, Sol, Insecte",  // S_BONUS_CLIMB
    "Bonus: Eau, Psy, Vol",  // S_BONUS_DIVE
    "Bonus: Glace, F\202e",  // S_BONUS_SKATE
    "Bonus: Feu, Dragon",  // S_BONUS_TORCH
    "Bonus: T\202n\212bres, Spectre, Poison",  // S_BONUS_TRAIL
    "%u kg",  // S_KG_FMT
    "%u,%u pts",  // S_PTS_FMT
    "%u:%02u",  // S_MINSEC_FMT
    "ARENES",  // S_GYMS
    "ARENES %s",  // S_GYMS_TITLE_FMT
    "Badges %u/8",  // S_BADGES_FMT
    "LIGUE",  // S_LEAGUE
    "MAITRE",  // S_CHAMPION
    "glisse: r\202gions",  // S_GYMS_HINT
    "Gagne d'abord les 8 badges",  // S_LEAGUE_LOCKED
    "D\202j\205 tent\202 aujourd'hui",  // S_GYM_TRIED
    "Gagne le badge d'avant",  // S_GYM_NEED_BADGE
    "Il faut 2 \205 la ferme",  // S_NEED_FARM2
    "Conseil 4",  // S_ELITE
    "Ma\214tre",  // S_CHAMP_ROLE
    "D\220FIER",  // S_CHALLENGE
    "REVANCHE",  // S_REMATCH
    "CHOISIS 2",  // S_PICK_TWO
    "SUIVANT",  // S_NEXT
    "\220QUIPE",  // S_LINEUP
    "Touche pour \202changer",  // S_LINEUP_HINT
    "JOUER",  // S_START
    "%s  Manche %u/3",  // S_ROUND_FMT
    "Gagn\202!",  // S_ROUND_WON
    "Perdu",  // S_ROUND_LOST
    "touche: suite",  // S_TAP_NEXT
    "%s obtenu!",  // S_GOT_BADGE_FMT
    "En plus: %s",  // S_ALSO_GOT_FMT
    "Perdu. R\202essaie demain",  // S_GYM_LOST
    "MAITRE!",  // S_LEAGUE_WON
    "Ligue finie. Reviens demain",  // S_LEAGUE_LOST
    "Normal",  // S_TY_NORMAL
    "Feu",  // S_TY_FIRE
    "Eau",  // S_TY_WATER
    "Plante",  // S_TY_GRASS
    "\220lectrik",  // S_TY_ELECTRIC
    "Glace",  // S_TY_ICE
    "Combat",  // S_TY_FIGHTING
    "Poison",  // S_TY_POISON
    "Sol",  // S_TY_GROUND
    "Vol",  // S_TY_FLYING
    "Psy",  // S_TY_PSYCHIC
    "Insec.",  // S_TY_BUG
    "Roche",  // S_TY_ROCK
    "Spectre",  // S_TY_GHOST
    "Dragon",  // S_TY_DRAGON
    "T\202n\212b.",  // S_TY_DARK
    "Acier",  // S_TY_STEEL
    "F\202e",  // S_TY_FAIRY
    "%u badges",  // S_BADGES_TOTAL_FMT
    "JEUX",  // S_HUB_FUN
    "P\210che, verger, mine...",  // S_HUB_FUN_HINT
    "JEUX  %ld",  // S_FUN_TITLE_FMT
    "VERGER",  // S_FUN_GARDEN
    "PECHE",  // S_FUN_FISH
    "MINE",  // S_FUN_MINE
    "TR\220SOR",  // S_FUN_QUEST
    "Plante Insecte Sol Poison F\202e",  // S_NEED_GARDEN
    "Il faut Eau Glace Dragon",  // S_NEED_FISH
    "Il faut Roche Acier Combat Feu",  // S_NEED_MINE
    "Normal Vol \220lec Psy Spectre T\202n\212bres",  // S_NEED_QUEST
    "%u dispo",  // S_FUN_WHO_FMT
    "%u pts",  // S_PTS_COST_FMT
    "Gagn\202 aux \202checs: double chance!",  // S_LUCK_WON
    "Jou\202 aux \202checs: +1 butin",  // S_LUCK_PLAYED
    "Joue aux \202checs pour la chance",  // S_LUCK_NONE
    "QUI Y VA?",  // S_WHO_GOES
    "Parti chercher un tr\202sor",  // S_AWAY
    "Encore %u min",  // S_MIN_LEFT_FMT
    "Encore %u h",  // S_HOURS_LEFT_FMT
    "M\226rs: %u",  // S_RIPE_FMT
    "Revenu! R\202cup\212re",  // S_QUEST_BACK
    "PLANTER",  // S_PLANT
    "ARROSER",  // S_WATER
    "R\220COLTE",  // S_REAP
    "Arros\202",  // S_WATERED
    "M\226r!",  // S_RIPE
    "Heure non r\202gl\202e",  // S_TIME_UNSET
    "LANCER",  // S_CAST
    "Attends que \207a morde",  // S_WAIT_BITE
    "Vite! Tape!",  // S_BITE
    "Belle prise!",  // S_GREAT_CATCH
    "Juste un petit",  // S_SMALL_CATCH
    "CREUSE",  // S_DIG
    "Tape le rocher!",  // S_TAP_ROCK
    "PARTIR",  // S_GO_OUT
    "Revient dans 1 h",  // S_BACK_IN_HOUR
    "R\220CUP\220RER",  // S_CLAIM
    "Quelqu'un est d\202j\205 parti",  // S_QUEST_BUSY
    "Tu obtiens",  // S_LOOT
    "FRUIT FORCE",  // S_ITEM_FRUIT_STA
    "FRUIT END.",  // S_ITEM_FRUIT_RES
    "FRUIT VIT.",  // S_ITEM_FRUIT_VIT
    "FRUIT D'OR",  // S_ITEM_FRUIT_GOLD
    "POISSON",  // S_ITEM_FISH
    "PERLE",  // S_ITEM_PEARL
    "\220CLAT M\220GA",  // S_ITEM_SHARD
    "OEUF EAU",  // S_ITEM_EGG_WATER
    "OEUF FOSSILE",  // S_ITEM_EGG_FOSSIL
    "Assez pour aujourd'hui: go\226ter",  // S_FRUIT_FULL
    "10 \202clats = 1 M\202ga-Gemme",  // S_SHARD_AUTO
    "FOR +3",  // S_FRUIT_STA_UP
    "END +3",  // S_FRUIT_RES_UP
    "VIT +3",  // S_FRUIT_VIT_UP
    "Tout +3, trop bien!",  // S_FRUIT_GOLD_UP
    "Si content!",  // S_PEARL_HAPPY
    "Miam, rassasi\202!",  // S_FISH_YUM
    "FERME",  // S_HUB_FARM
    "%u Pok\202mon",  // S_FARM_SUB_FMT
    "RESTAURER",  // S_RESTORE
    "x%u",  // S_OWN_FMT
    "Fort en: %s, %s",  // S_GOOD_AT_FMT
    "PV %u  ATT %u  D\220F %u  VIT %u",  // S_BASE_FMT
    "FOR %u  END %u  VIT %u",  // S_TRAIN_FMT
    "Change de co\202quipiers,",  // S_GYM_TIP1
    "ou donne-leur des fruits",  // S_GYM_TIP2
    "Badges",  // S_ST_BADGES
    "Titres Ligue",  // S_ST_CHAMP
    "Trouvailles",  // S_ST_FUN
    "%u h",  // S_HOURS_FMT
    "%u min",  // S_MINS_FMT
    "Acheter: %u pts?",  // S_BUY_FOR_FMT
    "D\202penser %u pts?",  // S_SPEND_Q_FMT
    "POINTS  %ld",  // S_BOOK_FMT
    "La semaine",  // S_THIS_WEEK
    "\220checs +%u, %u gagn\202es",  // S_BOOK_CHESS_FMT
    "Pas +%u  Autre +%u",  // S_BOOK_IN_FMT
    "Magasin -%u  Jeux -%u",  // S_BOOK_OUT_FMT
    "Sem. pass\202e: +%u  -%u",  // S_BOOK_LAST_FMT
    "Points surtout gagn\202s aux \202checs!",  // S_BOOK_CHESS_TOP
    "Joue aux \202checs, gagne plus",  // S_BOOK_MORE_CHESS
    "SEM. PASS\220E",  // S_WEEK_BANNER
    "\220checs +%u, d\202pens\202 %u",  // S_WEEK_SUM_FMT
    "HOCKEY",  // S_HOCKEY_BANNER
    "%u min auj., +%u pts",  // S_HOCKEY_FMT
    "%u min aujourd'hui (max atteint)",  // S_HOCKEY_MAX_FMT
    "AMIS",  // S_HUB_LINK
    "Rapproche les TamaPoke",  // S_HUB_LINK_HINT
    "Recherche d'amis...",  // S_LINK_WAITING
    "Encore personne",  // S_LINK_NOBODY
    "Touche: \210tre amis",  // S_LINK_TAP
    "Ami, connect\202",  // S_LINK_FRIEND_OK
    "Ami",  // S_LINK_FRIEND
    "Reconnecter",  // S_LINK_REPAIR
    "Trop loin",  // S_LINK_FAR
    "A mettre \205 jour",  // S_LINK_UPDATE
    "Dresseur de %s",  // S_LINK_ASK_FMT
    "Devenir amis?",  // S_LINK_ASK2
    "veut \210tre ton ami",  // S_LINK_ASKED2
    "Attente du OUI...",  // S_LINK_WAIT_YES
    "Pareil sur les deux?",  // S_LINK_CODE_HINT
    "Tu es ami avec %s!",  // S_LINK_DONE_FMT
    "\200a n'a pas march\202, r\202essaie",  // S_LINK_FAIL
    "R\202ponse: non",  // S_LINK_SAID_NO
    "Reconnecter?",  // S_LINK_REPAIR_Q
    "Liste d'amis pleine",  // S_LINK_FULL
    "JOUER",  // S_FR_PLAY
    "Sauter ensemble",  // S_FR_PLAY_SUB
    "CADEAU",  // S_FR_GIFT
    "De ton sac",  // S_FR_GIFT_SUB
    "COURSE",  // S_FR_RACE
    "\220preuves du tournoi",  // S_FR_RACE_SUB
    "ARENE",  // S_FR_GYM
    "Toi 2 + ami 1",  // S_FR_GYM_SUB
    "PHOTOS",  // S_FR_PHOTO
    "D\202j\205 %u",  // S_FR_PHOTO_SUB_FMT
    "Ami \205 mettre \205 jour",  // S_FR_OLD
    "Les 2: touchez vos Pok\202mon!",  // S_FR_HIFIVE_HINT
    "Tope l\205!",  // S_FR_HIFIVE
    "Quel cadeau?",  // S_FR_GIFT_PICK
    "Ton sac est vide",  // S_FR_GIFT_EMPTY
    "L'offrir?",  // S_FR_GIFT_Q
    "Attente de r\202ponse...",  // S_FR_GIFT_WAIT
    "%s t'envoie",  // S_FR_GIFT_IN_FMT
    "%s. L'accepter?",  // S_FR_GIFT_IN2_FMT
    "Cadeau livr\202!",  // S_FR_GIFT_SENT
    "Pas pris: remis dans ton sac",  // S_FR_GIFT_BACK
    "Re\207u: %s!",  // S_FR_GIFT_GOT_FMT
    "%s veut une course",  // S_FR_RACE_IN_FMT
    "%s veut une ar\212ne",  // S_FR_GYM_IN_FMT
    "%s - jouer?",  // S_FR_GO_Q_FMT
    "On attend ton ami...",  // S_FR_WAIT_FRIEND
    "Ton ami est occup\202",  // S_FR_BUSY
    "Son Pok\202mon ne peut pas venir",  // S_FR_CANT
    "Ton ami est parti",  // S_FR_GONE
    "Choisis 1 de la ferme",  // S_PICK_ONE
    "Gagn\202 ensemble!",  // S_FR_WON
    "Perdu cette fois",  // S_FR_LOST
    "Aucune photo",  // S_FR_NO_PHOTOS
    "Courez!",  // S_FR_RUN
    "Attrapez!",  // S_FR_CATCH
    "Dansez!",  // S_FR_DANCE
    "SE VOIR",  // S_LINK_TITLE
    "Se voir, \202crire",  // S_HUB_FRIENDS_SUB
    "Visite, carte, cadeau",  // S_ML_READY
    "Voyez-vous d'abord",  // S_ML_NEED_MEET
    "Pas encore d'amis",  // S_ML_NO_FRIENDS
    "SYNCHRO",  // S_ML_SYNC
    "Synchro bient\223t",  // S_ML_SYNCING
    "VISITE",  // S_ML_VISIT
    "Envoie ton partenaire",  // S_ML_VISIT_SUB
    "CARTE",  // S_ML_CARD
    "Un messager l'apporte",  // S_ML_CARD_SUB
    "CADEAU",  // S_ML_GIFT
    "%u en route",  // S_ML_ONWAY_FMT
    "Choisis un messager",  // S_ML_PICK_MSGR
    "Quel message?",  // S_ML_PICK_PHRASE
    "Choisis une image",  // S_ML_PICK_STICKER
    "%s l'apportera",  // S_ML_CARRIES_FMT
    "L'envoyer?",  // S_ML_SEND_Q
    "Voir %s?",  // S_ML_VISIT_Q_FMT
    "Envoy\202! Arrive \205 la prochaine synchro",  // S_ML_SENT
    "Trop de lettres, attends un peu",  // S_ML_FULL
    "Visites du jour finies",  // S_ML_LIMIT
    "De %s:",  // S_ML_FROM_CARD_FMT
    "%s t'envoie:",  // S_ML_FROM_GIFT_FMT
    "%s t'envoie %s en visite!",  // S_ML_VISITED_FMT
    "Un cadeau est revenu dans ton sac",  // S_ML_BACK
    "Touche: ouvrir",  // S_ML_TAP
    "Coucou!",  // S_PH_HELLO
    "Pense \205 toi!",  // S_PH_MISS
    "On joue!",  // S_PH_PLAY
    "A demain!",  // S_PH_TOMORROW
    "Bonjour!",  // S_PH_MORNING
    "Beaux r\210ves!",  // S_PH_DREAMS
    "Merci!",  // S_PH_THANKS
    "Tu vas y arriver!",  // S_PH_CHEER
    "Bon anniversaire!",  // S_PH_BIRTHDAY
    "Super journ\202e!",  // S_PH_HAPPY
    "J'ai gagn\202 aux \202checs!",  // S_PH_CHESS
    "Mon Pok\202mon a \202volu\202!",  // S_PH_EVOLVED
    "COPIE",  // S_BACKUP
    "SAUVER",  // S_BK_SAVE
    "Faire une copie?",  // S_BK_SAVE_Q
    "Copie sauv\202e",  // S_BK_SAVED
    "Copie rat\202e",  // S_BK_FAIL
    "BONUS",  // S_REWARD_BANNER
    "+%u pts (%u auj.)",  // S_REWARD_FMT
    "Hockey +%u  Bonus +%u",  // S_BOOK_EXTRA_FMT
    "Il dort: pas d'\202volution",  // S_EVO_ASLEEP
    "Sa forme suivante est \205 la ferme",  // S_EVO_FARM
    "Ville r\202gl\202e",  // S_PLACE_OK
    "Ville introuvable",  // S_PLACE_BAD
    "POTION END.",  // S_ITEM_POTION_END
    "FORT",  // S_VOL_HIGH
    "MOYEN",  // S_VOL_MED
    "DOUX",  // S_VOL_LOW
    "%uh %umin pour Niv.%u",  // S_NEXT_LVL_H_FMT
    "R\212gle d'abord le WI-FI",  // S_ML_NO_WIFI
    "Enregistre 10 Pok\202mon de",  // S_UNLOCK_EASY_HINT
    "MENTHE",  // S_ITEM_MINT
    "Il y en a d\202j\205 un \205 la ferme",  // S_FARM_HAS_ONE
    "\220CHANGER",  // S_FR_TRADE
    "Pok\202mon de la ferme",  // S_FR_TRADE_SUB
    "%s veut \202changer :",  // S_FR_TRADE_IN_FMT
    "\220changer!",  // S_FR_TRADE_GO
    "Tu as re\207u %s!",  // S_FR_TRADE_GOT_FMT
    "Pas d'\202change cette fois",  // S_FR_TRADE_NO
    "%s en a d\202j\205 un",  // S_FR_TRADE_HAS_FMT
    "Choisis-en un autre",  // S_FR_TRADE_SAME
    "BONBON CHROMA",  // S_ITEM_SHINY_CANDY
    "%s est chromatique!",  // S_SHINY_NOW_FMT
    "Pas de couleurs chroma",  // S_NO_SHINY_ART
    "Inviter",  // S_G_INVITE
    "Invitation possible",  // S_G_READY
    "%s: avant %u h",  // S_G_WAIT_FMT
    "On attend %s",  // S_G_LATE_FMT
    "%s en visite",  // S_G_STAYING_FMT
    "%s: plus tard",  // S_G_DECLINED_FMT
    "Dans %u h",  // S_G_AGAIN_FMT
    "%s en chemin",  // S_G_TRAVEL_FMT
    "%s: encore %u h",  // S_G_AT_FMT
    "%s est chez %s",  // S_G_AWAY_FMT
    "Toute la journ\202e",  // S_G_STAY
    "Soir\202e pyjama",  // S_G_NIGHT
    "Au chantier",  // S_G_WORK
    "Retour \205 %u h",  // S_G_TODAY_FMT
    "Retour demain \205 %u h",  // S_G_TOMORROW_FMT
    "Retour apr\212s-demain \205 %u h",  // S_G_LATER_FMT
    "D\212s %u h",  // S_G_FROM_FMT
    "Inviter %s ?",  // S_G_ASK_FMT
    "%s invite ton Pok\202mon !",  // S_G_INVITED_FMT
    "Choisir",  // S_G_PICK
    "Plus tard",  // S_G_NEXT_TIME
    "%s chez %s ?",  // S_G_GO_FMT
    "Choisis ton partenaire",  // S_G_NEW_COMP
    "Il faut un ami \205 la ferme",  // S_G_NEED_COMP
    "De chez %s, voici %s !",  // S_GS_WELCOME
    "Au revoir !",  // S_GS_BYE
    "J'attends un ami pour jouer",  // S_GS_WAIT
    "Me revoil\205 !",  // S_GS_BACK
    "On a marqu\202 %u buts !",  // S_GS_GOALS
    "Petits lits et veilleuse !",  // S_GS_BEDS
    "On a pos\202 %u briques !",  // S_GS_BRICKS
    "GO PLUS",  // S_HUB_PGO
    "Capture et tourne seul",  // S_HUB_PGO_HINT
    "ON",  // S_PGO_ON
    "OFF",  // S_PGO_OFF
    "\220teint",  // S_PGO_ST_OFF
    "Pas de carte SD",  // S_PGO_ST_NO_SD
    "secrets.csv manque",  // S_PGO_ST_NO_SECRETS
    "Bluetooth en panne",  // S_PGO_ST_FAILED
    "En pause (amis)",  // S_PGO_ST_PAUSED
    "J'attends le t\202l\202phone",  // S_PGO_ST_WAITING
    "Appairage...",  // S_PGO_ST_HANDSHAKE
    "Connect\202",  // S_PGO_ST_CONNECTED
    "Pris %u Tourn\202 %u Fuis %u",  // S_PGO_TODAY_FMT
    "Points %u/%u  Objets %u/%u",  // S_PGO_PTS_FMT
    "Arr\210t dans %u:%02u",  // S_PGO_IDLE_FMT
    "Use plus la batterie",  // S_PGO_BATTERY
    "GO Plus \202teint: pas de t\202l",  // S_PGO_AUTO_OFF
    "GO Plus a trouv\202 %s!",  // S_PGO_ITEM_FMT
    "On part chasser!",  // S_SAY_PGO_HI
    "Le sac est plein!",  // S_SAY_PGO_BAG
    "Plus de place!",  // S_SAY_PGO_BOX
    "Plus de balls!",  // S_SAY_PGO_BALLS
    "Pris %u, tourn\202 %u!",  // S_SAY_PGO_AWAY_FMT
    "Pas +%u GO+ +%u Autre +%u",  // S_BOOK_IN_PGO_FMT
  },
  // ---------------- DE ----------------
  {
    "Entwickelt sich!",  // S_EVOLVING
    "Mampf mampf!",  // S_EATING
    "Gef\204llt ihm!",  // S_LIKES
    "Hat Hunger!",  // S_HUNGRY
    "Braucht ein Bad!",  // S_NEEDS_BATH
    "Ersch\224pft...",  // S_EXHAUSTED
    "Traurig...",  // S_SAD
    "Etwas rundlich...",  // S_CHUBBY
    "Es ist SHINY!!",  // S_IS_SHINY
    "Es ist froh",  // S_HAPPY
    "DANKE! Bis bald auf der Farm",  // S_FAREWELL
    "Es ist weg...",  // S_RUNAWAY
    "Tsch\201ss! Winkt",  // S_GOODBYE
    "EI",  // S_EGG_HDR
    "Legend\204res Ei!?",  // S_EGG_LEGEND
    "Seltenes Ei!",  // S_EGG_RARE
    "Ber\201hre das Ei...",  // S_EGG_TOUCH
    "Es bewegt sich!",  // S_EGG_MOVES
    "Fast so weit!",  // S_EGG_ALMOST
    "POK\220DEX %u/1025",  // S_POKEDEX_FMT
    "%s%s Lv.%u",  // S_NAME_FMT
    "%s freilassen?",  // S_RELEASE_FMT
    "JA",  // S_YES
    "NEIN",  // S_NO
    "OPTIONEN",  // S_SET_TIME
    "nach oben: zur\201ck",  // S_CLOCK_CANCEL
    "Sprache",  // S_LANG_LABEL
    "MEDAILLE!",  // S_MEDAL_BANNER
    "TOLL!",  // S_GREAT
    "%u TAGE SERIE!",  // S_STREAK_DAYS_FMT
    "SERIE %u  rek %u",  // S_STREAK_FMT
    "BND",  // S_VIN
    "ALTER %lu Tage",  // S_INFO_FMT
    "Name tippen: umbenennen",  // S_RENAME_HINT
    "WERTE",  // S_BATTLE
    "KRA",  // S_STAT_ATK
    "AUS",  // S_STAT_DEF
    "INI",  // S_STAT_SPE
    "GEW",  // S_STAT_WGT
    "MEDAILLEN %d/%d",  // S_MEDALS_FMT
    "tippen: zur\201ck",  // S_BACK
    "NAME:",  // S_NAME
    "tipp: zur\201ck",  // S_DETAIL_BACK
    "ESS",  // S_BAR_FOOD
    "FRO",  // S_BAR_JOY
    "ENE",  // S_BAR_ENE
    "HYG",  // S_BAR_HYG
    "FORTSCHRITT",  // S_PROGRESS
    "Lv.%u",  // S_LVL_FMT
    "%u min bis Lv.%u",  // S_NEXT_LVL_FMT
    "ENTWICKLUNG",  // S_EVO_LABEL
    "Endform",  // S_FINAL_FORM
    "Bereit zur Entwicklung!",  // S_EVO_READY
    "Alles >=40 zur Entwicklung",  // S_EVO_BLOCKED
    "Entwicklung in %uT %uh",  // S_EVO_IN_FMT
    "Patzer: %u",  // S_MISTAKES_FMT
    "TON AN",  // S_SND_ON
    "TON AUS",  // S_SND_OFF
    "ENTWICKELN",  // S_EVO_TAP
    "%s will zur Farm",  // S_FAREWELL_BTN
    "%s f\201hlt sich verlassen...",  // S_RUNAWAY_BTN
    "Entwickeln?",  // S_EVO_Q
    "Form behalten",  // S_EVO_KEEP
    "Zur Farm schicken?",  // S_FAR_Q
    "Zur Farm",  // S_FAR_GO
    "Zusammen bleiben",  // S_FAR_STAY
    "W\204hle deinen Starter",  // S_CHOOSE_STARTER
    "Keine Sprites",  // S_NO_SPRITES
    "Auf die SD laden",  // S_LOAD_SPRITES
    "Ist krank...",  // S_SICK
    "Behalten",  // S_COLLECT
    "Freilassen",  // S_RELEASE
    "FARM %u",  // S_FARM_FMT
    "Farm ist leer",  // S_FARM_EMPTY
    "Tauschen",  // S_SWAP
    "Erst das Ei ausbr\201ten",  // S_HATCH_FIRST
    "Ab auf die Farm!",  // S_TO_FARM
    "Braucht SD-Karte",  // S_NEED_SD
    "KANTO",  // S_REGION_1
    "JOHTO",  // S_REGION_2
    "HOENN",  // S_REGION_3
    "SINNOH",  // S_REGION_4
    "EINALL",  // S_REGION_5
    "KALOS",  // S_REGION_6
    "ALOLA",  // S_REGION_7
    "GALAR",  // S_REGION_8
    "PALDEA",  // S_REGION_9
    "SHOP  %ld",  // S_SHOP_FMT
    "BEUTEL",  // S_BAG
    "BONBON",  // S_ITEM_CANDY
    "MEDIZIN",  // S_ITEM_MEDICINE
    "KRAFTTRANK",  // S_ITEM_POTION_STR
    "TEMPOTRANK",  // S_ITEM_POTION_SPD
    "SHINYPIN",  // S_ITEM_SHINY_CHARM
    "EI",  // S_ITEM_EGG_COMMON
    "SELTENES EI",  // S_ITEM_EGG_RARE
    "LEGENDEN-EI",  // S_ITEM_EGG_LEGEND
    "Gekauft!",  // S_BOUGHT
    "Nicht genug Punkte",  // S_NO_POINTS
    "Keins mehr - Shop",  // S_NONE_LEFT
    "Fertig!",  // S_USED
    "Schon am Maximum",  // S_MAXED
    "Nicht krank",  // S_NOT_SICK
    "Gilt f\201rs n\204chste Ei",  // S_CHARM_AUTO
    "Nur ohne Partner",  // S_EGG_NEED_EMPTY
    "Kein Partner",  // S_NO_PARTNER
    "W\204hle ein Ei",  // S_PICK_EGG
    "SHOP",  // S_GO_SHOP
    "%u Spiele %u Siege",  // S_REPORT_FMT
    "+%ld Punkte",  // S_REPORT_PTS_FMT
    "Neuer Rekord!",  // S_REPORT_BEST
    "WI-FI",  // S_WIFI_SETUP
    "Handy: TamaPoke verbinden",  // S_WIFI_HINT1
    "\224ffne 192.168.4.1",  // S_WIFI_HINT2
    "Wi-Fi gemerkt",  // S_WIFI_SAVED
    "Lade Schachspiele...",  // S_SYNCING
    "Sync-Fehler",  // S_SYNC_FAIL
    "Frohes neues Jahr!",  // S_HOL_NEWYEAR
    "Frohes Mondneujahr!",  // S_HOL_CNY
    "Laternenfest!",  // S_HOL_LANTERN
    "Sch\224nen Valentinstag!",  // S_HOL_VALENTINE
    "Frohe Ostern!",  // S_HOL_EASTER
    "Sch\224nen Muttertag!",  // S_HOL_MOTHER
    "Drachenbootfest!",  // S_HOL_DRAGONBOAT
    "Sch\224nen Vatertag!",  // S_HOL_FATHER
    "Sch\224nen Kanadatag!",  // S_HOL_CANADA
    "Frohes Mondfest!",  // S_HOL_MIDAUTUMN
    "Frohes Erntedankfest!",  // S_HOL_THANKSGIVING
    "Sch\224nes Halloween!",  // S_HOL_HALLOWEEN
    "Frohe Weihnachten!",  // S_HOL_CHRISTMAS
    "Frohen Geburtstag, %s!",  // S_HOL_BIRTHDAY
    "%s-DEX VOLL!",  // S_REGION_DONE_FMT
    "+%d Pkt.  Shiny-Ei!",  // S_REGION_REWARD_FMT
    "SHINY-LEGENDE",  // S_ITEM_EGG_REGION
    "Liebt den Regen!",  // S_WX_LIKE_RAIN
    "Mag keinen Regen...",  // S_WX_HATE_RAIN
    "Schnee! Juhu!",  // S_WX_LIKE_SNOW
    "Brr... so kalt",  // S_WX_COLD
    "Herrliche Sonne!",  // S_WX_LIKE_SUN
    "SCHRITTE HEUTE %lu",  // S_STEPS_FMT
    "ALBUM",  // S_ALBUM
    "ALBUM %d",  // S_ALBUM_FMT
    "Keine Erinnerungen",  // S_ALBUM_EMPTY
    "In Rente auf der Farm",  // S_END_FAREWELL
    "Weggelaufen",  // S_END_RUNAWAY
    "In Freiheit",  // S_END_RELEASE
    "Zur Farm",  // S_END_FARM
    "Gelassen",  // S_NAT_EASY
    "Vielfra\341",  // S_NAT_GLUTTON
    "Verspielt",  // S_NAT_PLAYFUL
    "Sauber",  // S_NAT_TIDY
    "Faul",  // S_NAT_LAZY
    "Guten Morgen!",  // S_SAY_MORNING
    "Ich werde m\201de...",  // S_SAY_NIGHT
    "Eine Beere, bitte...",  // S_SAY_HUNGRY
    "Badezeit?",  // S_SAY_DIRTY
    "Spiel mit mir!",  // S_SAY_BORED
    "So m\201de...",  // S_SAY_TIRED
    "%u Spiele gewonnen!",  // S_SAY_CHESS_WIN_FMT
    "Gestern toll gespielt!",  // S_SAY_CHESS_PLAYED
    "Hab dich lieb, %s!",  // S_SAY_LOVE
    "Hallo!",  // S_SAY_HI
    "Mein Bauch knurrt",  // S_SAY_GLUTTON
    "Spielen wir!",  // S_SAY_PLAYFUL
    "Ich bin gern sauber",  // S_SAY_TIDY
    "Noch f\201nf Minuten",  // S_SAY_LAZY
    "So ein sch\224ner Tag",  // S_SAY_EASY
    "Band",  // S_ACC_BOW
    "Blume",  // S_ACC_FLOWER
    "Kappe",  // S_ACC_CAP
    "Hexenhut",  // S_ACC_WITCH
    "Zylinder",  // S_ACC_TOPHAT
    "Krone",  // S_ACC_CROWN
    "ACCESSOIRES",  // S_ACCESSORIES
    "GEKAUFT",  // S_OWNED
    "ANGEZOGEN",  // S_WEARING
    "Angezogen!",  // S_PUT_ON
    "Ausgezogen",  // S_TAKE_OFF
    "%s ist zu Besuch!",  // S_VISIT_FMT
    "Noch kein Backup",  // S_NO_BACKUP
    "Dieses Backup laden?",  // S_RESTORE_Q
    "Lade Backup...",  // S_RESTORING
    "So sch\224n~",  // S_SAY_STROKE
    "FARM-ERNTE!",  // S_HARVEST
    "+%u Pkt.",  // S_HARVEST_PTS_FMT
    "Hihi~",  // S_SAY_HEAD
    "Kicher kicher!",  // S_SAY_BELLY
    "Haha, das kitzelt!",  // S_SAY_TICKLE
    "He, lass das!",  // S_SAY_ANNOYED
    "Huiii!",  // S_SAY_SPIN
    "Lecker!",  // S_SAY_YUM
    "So toll!",  // S_SAY_FUN
    "*streeeck*",  // S_SAY_STRETCH
    "Medizin genommen!",  // S_SAY_SELFMED
    "EVO-TRANK",  // S_ITEM_POTION_EVO
    "Jetzt nicht n\224tig",  // S_CANT_USE
    "GESPERRT",  // S_REGION_LOCKED
    "Registriere alle Ei-Pok\202mon aus",  // S_UNLOCK_HINT
    "NEUE REGION!",  // S_REGION_UNLOCK
    "Energie sinkt %u%% langsamer",  // S_FX_STA_FMT
    "Freude sinkt %u%% langsamer",  // S_FX_VIT_FMT
    "%u%% seltener krank",  // S_FX_RES_FMT
    "%u/%u",  // S_DATE_FMT
    "SO",  // S_WD_0
    "MO",  // S_WD_1
    "DI",  // S_WD_2
    "MI",  // S_WD_3
    "DO",  // S_WD_4
    "FR",  // S_WD_5
    "SA",  // S_WD_6
    "STATS",  // S_STATS
    "Gepflegt",  // S_ST_RAISED
    "Pok\202dex",  // S_ST_DEX
    "Shiny",  // S_ST_SHINY
    "Regionen offen",  // S_ST_UNLOCKED
    "Regionen fertig",  // S_ST_DONE
    "Beste Serie",  // S_ST_STREAK
    "Medaillen",  // S_ST_MEDALS
    "Schritte",  // S_ST_STEPS
    "Schachpunkte",  // S_ST_CHESS
    "Farm",  // S_ST_FARM
    "tipp: \224ffnen",  // S_TAP_OPEN
    "JETZT SYNC",  // S_SYNC_NOW
    "Nichts Neues",  // S_SYNC_NONE
    "auch deinen chess.com-Namen",  // S_WIFI_HINT3
    "chess.com-Name in WI-FI eintragen",  // S_NEED_CHESS
    "10.000 Schritte! +10 Pkt.",  // S_SAY_STEP_BONUS
    "ABENTEUER",  // S_HUB_TITLE
    "TURNIER",  // S_HUB_SPORTS
    "Mega-Stein gewinnen",  // S_HUB_SPORTS_HINT
    "Schl\204ft...",  // S_ASLEEP
    "wisch rechts: zur\201ck",  // S_SWIPE_R_BACK
    "MEGA-STEIN",  // S_ITEM_MEGA_STONE
    "MEGA-%s%s",  // S_MEGA_NAME_FMT
    "Keine Mega-Form",  // S_MEGA_NO_FORM
    "Schon Mega",  // S_MEGA_ALREADY
    "MEGA-ENTWICKELT!",  // S_SAY_MEGA
    "Wieder normal",  // S_SAY_MEGA_END
    "100m-LAUF",  // S_EV_SPRINT
    "H\232RDEN",  // S_EV_HURDLES
    "50m KRAUL",  // S_EV_SWIM
    "WEITSPRUNG",  // S_EV_LONGJUMP
    "HOCHSPRUNG",  // S_EV_HIGHJUMP
    "Tempo z\204hlt",  // S_HOW_SPRINT
    "Tempo & Sprungkraft",  // S_HOW_HURDLES
    "Tempo und Ausdauer",  // S_HOW_SWIM
    "Kraft und Tempo",  // S_HOW_LONGJUMP
    "Kraft z\204hlt",  // S_HOW_HIGHJUMP
    "tippen: Start",  // S_TAP_START
    "LOS!",  // S_GO
    "GOLD!",  // S_GOLD
    "SILBER",  // S_SILVER
    "BRONZE",  // S_BRONZE
    "Mega-Stein erhalten!",  // S_GOT_STONE
    "Stein heute schon geholt",  // S_STONE_TODAY
    "%u,%u s",  // S_SECS_FMT
    "%u,%02u m",  // S_METERS_FMT
    "gegen %s & %s",  // S_VS_FMT
    "Zu m\201de",  // S_TOO_TIRED
    "DU",  // S_YOU
    "Bonus: Elektro, Kampf",  // S_BONUS_SPRINT
    "Bonus: Kampf, K\204fer",  // S_BONUS_HURDLES
    "Bonus: Wasser, Eis",  // S_BONUS_SWIM
    "Bonus: Kampf, Flug",  // S_BONUS_LONGJUMP
    "Bonus: Flug, Psycho",  // S_BONUS_HIGHJUMP
    "Du +%u%%",  // S_BONUS_UP_FMT
    "Du -%u%%",  // S_BONUS_DOWN_FMT
    "Im Gras: ",  // S_GRASS_FOUND
    "Handy-Schrittcode",  // S_ST_PHONE
    "GEWICHTE",  // S_EV_LIFT
    "KLETTERN",  // S_EV_CLIMB
    "TAUCHEN",  // S_EV_DIVE
    "EISLAUF",  // S_EV_SKATE
    "FACKELLAUF",  // S_EV_TORCH
    "CROSSLAUF",  // S_EV_TRAIL
    "Kraft z\204hlt",  // S_HOW_LIFT
    "Kraft und Tempo",  // S_HOW_CLIMB
    "Technik z\204hlt",  // S_HOW_DIVE
    "Tempo z\204hlt",  // S_HOW_SKATE
    "Ausdauer z\204hlt",  // S_HOW_TORCH
    "Von allem etwas",  // S_HOW_TRAIL
    "Bonus: Kampf, Stahl, Gestein",  // S_BONUS_LIFT
    "Bonus: Gestein, Boden, K\204fer",  // S_BONUS_CLIMB
    "Bonus: Wasser, Psycho, Flug",  // S_BONUS_DIVE
    "Bonus: Eis, Fee",  // S_BONUS_SKATE
    "Bonus: Feuer, Drache",  // S_BONUS_TORCH
    "Bonus: Unlicht, Geist, Gift",  // S_BONUS_TRAIL
    "%u kg",  // S_KG_FMT
    "%u,%u Pkt.",  // S_PTS_FMT
    "%u:%02u",  // S_MINSEC_FMT
    "ARENEN",  // S_GYMS
    "%s-ARENEN",  // S_GYMS_TITLE_FMT
    "Orden %u/8",  // S_BADGES_FMT
    "LIGA",  // S_LEAGUE
    "CHAMP",  // S_CHAMPION
    "wischen: Regionen",  // S_GYMS_HINT
    "Erst alle 8 Orden holen",  // S_LEAGUE_LOCKED
    "Heute schon versucht",  // S_GYM_TRIED
    "Hol erst den Orden davor",  // S_GYM_NEED_BADGE
    "Braucht 2 auf der Farm",  // S_NEED_FARM2
    "Top Vier",  // S_ELITE
    "Champ",  // S_CHAMP_ROLE
    "ANTRETEN",  // S_CHALLENGE
    "REVANCHE",  // S_REMATCH
    "NIMM 2",  // S_PICK_TWO
    "WEITER",  // S_NEXT
    "TEAM",  // S_LINEUP
    "Tipp eigene: tauschen",  // S_LINEUP_HINT
    "START",  // S_START
    "%s  Runde %u/3",  // S_ROUND_FMT
    "Gewonnen!",  // S_ROUND_WON
    "Verloren",  // S_ROUND_LOST
    "tippen: weiter",  // S_TAP_NEXT
    "%s erhalten!",  // S_GOT_BADGE_FMT
    "Dazu: %s",  // S_ALSO_GOT_FMT
    "Verloren. Morgen nochmal",  // S_GYM_LOST
    "CHAMP!",  // S_LEAGUE_WON
    "Liga vorbei. Morgen nochmal",  // S_LEAGUE_LOST
    "Normal",  // S_TY_NORMAL
    "Feuer",  // S_TY_FIRE
    "Wasser",  // S_TY_WATER
    "Pflanze",  // S_TY_GRASS
    "Elektro",  // S_TY_ELECTRIC
    "Eis",  // S_TY_ICE
    "Kampf",  // S_TY_FIGHTING
    "Gift",  // S_TY_POISON
    "Boden",  // S_TY_GROUND
    "Flug",  // S_TY_FLYING
    "Psycho",  // S_TY_PSYCHIC
    "K\204fer",  // S_TY_BUG
    "Gestein",  // S_TY_ROCK
    "Geist",  // S_TY_GHOST
    "Drache",  // S_TY_DRAGON
    "Unlicht",  // S_TY_DARK
    "Stahl",  // S_TY_STEEL
    "Fee",  // S_TY_FAIRY
    "%u Orden",  // S_BADGES_TOTAL_FMT
    "SPASS",  // S_HUB_FUN
    "Angeln, Ernten, Graben",  // S_HUB_FUN_HINT
    "SPASS  %ld",  // S_FUN_TITLE_FMT
    "OBSTGARTEN",  // S_FUN_GARDEN
    "ANGELN",  // S_FUN_FISH
    "MINE",  // S_FUN_MINE
    "SCHATZSUCHE",  // S_FUN_QUEST
    "Pflanze K\204fer Boden Gift Fee",  // S_NEED_GARDEN
    "Braucht Wasser Eis Drache",  // S_NEED_FISH
    "Braucht Gestein Stahl Kampf Feuer",  // S_NEED_MINE
    "Normal Flug Elektro Psy Geist Unlicht",  // S_NEED_QUEST
    "%u passen",  // S_FUN_WHO_FMT
    "%u Pkt.",  // S_PTS_COST_FMT
    "Schachsieg: doppeltes Gl\201ck!",  // S_LUCK_WON
    "Schach gespielt: +1 Beute",  // S_LUCK_PLAYED
    "Schach spielen bringt Gl\201ck",  // S_LUCK_NONE
    "WER GEHT?",  // S_WHO_GOES
    "Auf Schatzsuche",  // S_AWAY
    "noch %u Min.",  // S_MIN_LEFT_FMT
    "noch %u Std.",  // S_HOURS_LEFT_FMT
    "%u reif",  // S_RIPE_FMT
    "Zur\201ck! Abholen",  // S_QUEST_BACK
    "PFLANZEN",  // S_PLANT
    "GIESSEN",  // S_WATER
    "ERNTE",  // S_REAP
    "Gegossen",  // S_WATERED
    "Reif!",  // S_RIPE
    "Uhrzeit fehlt noch",  // S_TIME_UNSET
    "WERFEN",  // S_CAST
    "Warte auf Biss...",  // S_WAIT_BITE
    "Jetzt! Tipp!",  // S_BITE
    "Super Fang!",  // S_GREAT_CATCH
    "Nur ein Kleiner",  // S_SMALL_CATCH
    "GRABEN",  // S_DIG
    "Stein antippen!",  // S_TAP_ROCK
    "LOSGEHEN",  // S_GO_OUT
    "In 1 Std. zur\201ck",  // S_BACK_IN_HOUR
    "ABHOLEN",  // S_CLAIM
    "Schon jemand unterwegs",  // S_QUEST_BUSY
    "Erhalten",  // S_LOOT
    "KRAFTFRUCHT",  // S_ITEM_FRUIT_STA
    "AUSD.FRUCHT",  // S_ITEM_FRUIT_RES
    "TEMPOFRUCHT",  // S_ITEM_FRUIT_VIT
    "GOLDFRUCHT",  // S_ITEM_FRUIT_GOLD
    "FISCH",  // S_ITEM_FISH
    "PERLE",  // S_ITEM_PEARL
    "MEGA-SPLITTER",  // S_ITEM_SHARD
    "WASSER-EI",  // S_ITEM_EGG_WATER
    "FOSSIL-EI",  // S_ITEM_EGG_FOSSIL
    "Heute satt: nur ein Snack",  // S_FRUIT_FULL
    "10 Splitter = 1 Mega-Stein",  // S_SHARD_AUTO
    "KRA +3",  // S_FRUIT_STA_UP
    "AUS +3",  // S_FRUIT_RES_UP
    "INI +3",  // S_FRUIT_VIT_UP
    "Alles +3, so froh!",  // S_FRUIT_GOLD_UP
    "So froh!",  // S_PEARL_HAPPY
    "Mmh, so satt!",  // S_FISH_YUM
    "FARM",  // S_HUB_FARM
    "%u Pok\202mon",  // S_FARM_SUB_FMT
    "LADEN",  // S_RESTORE
    "x%u",  // S_OWN_FMT
    "Stark in: %s, %s",  // S_GOOD_AT_FMT
    "KP %u  ANG %u  VER %u  INI %u",  // S_BASE_FMT
    "KRA %u  AUS %u  INI %u",  // S_TRAIN_FMT
    "Probier andere Partner,",  // S_GYM_TIP1
    "oder trainier mit Obst",  // S_GYM_TIP2
    "Orden",  // S_ST_BADGES
    "Ligatitel",  // S_ST_CHAMP
    "Spa\341-Funde",  // S_ST_FUN
    "%u h",  // S_HOURS_FMT
    "%u min",  // S_MINS_FMT
    "F\201r %u Pkt kaufen?",  // S_BUY_FOR_FMT
    "%u Pkt. zahlen?",  // S_SPEND_Q_FMT
    "PUNKTE  %ld",  // S_BOOK_FMT
    "Diese Woche",  // S_THIS_WEEK
    "Schach +%u (%u Siege)",  // S_BOOK_CHESS_FMT
    "Schritte +%u  Sonst +%u",  // S_BOOK_IN_FMT
    "Shop -%u  Spa\341 -%u",  // S_BOOK_OUT_FMT
    "Letzte Woche: +%u  -%u",  // S_BOOK_LAST_FMT
    "Die meisten Punkte vom Schach!",  // S_BOOK_CHESS_TOP
    "Spiel Schach f\201r mehr Punkte",  // S_BOOK_MORE_CHESS
    "LETZTE WOCHE",  // S_WEEK_BANNER
    "Schach +%u, Ausgaben %u",  // S_WEEK_SUM_FMT
    "EISHOCKEY",  // S_HOCKEY_BANNER
    "Heute %u Min., +%u Pkt.",  // S_HOCKEY_FMT
    "Heute %u Min. (Max. erreicht)",  // S_HOCKEY_MAX_FMT
    "FREUNDE",  // S_HUB_LINK
    "Ger\204te nebeneinander",  // S_HUB_LINK_HINT
    "Suche Freunde...",  // S_LINK_WAITING
    "Noch niemand da",  // S_LINK_NOBODY
    "Tippen: befreunden",  // S_LINK_TAP
    "Freund, verbunden",  // S_LINK_FRIEND_OK
    "Freund",  // S_LINK_FRIEND
    "Neu koppeln",  // S_LINK_REPAIR
    "Zu weit",  // S_LINK_FAR
    "Braucht Update",  // S_LINK_UPDATE
    "Trainer von %s",  // S_LINK_ASK_FMT
    "Freunde sein?",  // S_LINK_ASK2
    "m\224chte Freunde sein",  // S_LINK_ASKED2
    "Warte auf JA...",  // S_LINK_WAIT_YES
    "Beide Codes gleich?",  // S_LINK_CODE_HINT
    "Befreundet mit %s!",  // S_LINK_DONE_FMT
    "Hat nicht geklappt, nochmal",  // S_LINK_FAIL
    "Sie sagten Nein",  // S_LINK_SAID_NO
    "Neu koppeln?",  // S_LINK_REPAIR_Q
    "Freundesliste ist voll",  // S_LINK_FULL
    "SPIELEN",  // S_FR_PLAY
    "Zusammen herumh\201pfen",  // S_FR_PLAY_SUB
    "GEBEN",  // S_FR_GIFT
    "Aus dem Beutel",  // S_FR_GIFT_SUB
    "RENNEN",  // S_FR_RACE
    "Turnier-Sportarten",  // S_FR_RACE_SUB
    "ARENA",  // S_FR_GYM
    "Du 2 + Freund 1",  // S_FR_GYM_SUB
    "FOTOS",  // S_FR_PHOTO
    "%u bisher",  // S_FR_PHOTO_SUB_FMT
    "Freund braucht Update",  // S_FR_OLD
    "Tippt beide euer Pok\202mon!",  // S_FR_HIFIVE_HINT
    "Abklatschen!",  // S_FR_HIFIVE
    "Was schenken?",  // S_FR_GIFT_PICK
    "Dein Beutel ist leer",  // S_FR_GIFT_EMPTY
    "Verschenken?",  // S_FR_GIFT_Q
    "Warte auf Antwort...",  // S_FR_GIFT_WAIT
    "%s schenkt dir",  // S_FR_GIFT_IN_FMT
    "%s. Annehmen?",  // S_FR_GIFT_IN2_FMT
    "Geschenk ist da!",  // S_FR_GIFT_SENT
    "Abgelehnt: wieder im Beutel",  // S_FR_GIFT_BACK
    "+1 %s!",  // S_FR_GIFT_GOT_FMT
    "%s will ein Rennen",  // S_FR_RACE_IN_FMT
    "%s will zur Arena",  // S_FR_GYM_IN_FMT
    "%s - los?",  // S_FR_GO_Q_FMT
    "Warte auf deinen Freund...",  // S_FR_WAIT_FRIEND
    "Freund hat keine Zeit",  // S_FR_BUSY
    "Das Pok\202mon kann jetzt nicht",  // S_FR_CANT
    "Dein Freund ist weg",  // S_FR_GONE
    "Nimm 1 von der Farm",  // S_PICK_ONE
    "Teamsieg!",  // S_FR_WON
    "Diesmal verloren",  // S_FR_LOST
    "Noch keine Fotos",  // S_FR_NO_PHOTOS
    "Rennt!",  // S_FR_RUN
    "Fangen!",  // S_FR_CATCH
    "Tanzt!",  // S_FR_DANCE
    "TREFFEN",  // S_LINK_TITLE
    "Treffen und Post",  // S_HUB_FRIENDS_SUB
    "Besuch, Karte, Paket",  // S_ML_READY
    "Erst einmal treffen",  // S_ML_NEED_MEET
    "Noch kein Freund",  // S_ML_NO_FRIENDS
    "JETZT SYNC",  // S_ML_SYNC
    "Sync gleich",  // S_ML_SYNCING
    "BESUCH",  // S_ML_VISIT
    "Schick deinen Partner",  // S_ML_VISIT_SUB
    "POSTKARTE",  // S_ML_CARD
    "Ein Bote bringt sie hin",  // S_ML_CARD_SUB
    "PAKET",  // S_ML_GIFT
    "%u unterwegs",  // S_ML_ONWAY_FMT
    "W\204hle einen Boten",  // S_ML_PICK_MSGR
    "Was schreiben?",  // S_ML_PICK_PHRASE
    "W\204hle ein Bild",  // S_ML_PICK_STICKER
    "%s bringt es hin",  // S_ML_CARRIES_FMT
    "Abschicken?",  // S_ML_SEND_Q
    "%s besuchen?",  // S_ML_VISIT_Q_FMT
    "Gesendet! Kommt beim n\204chsten Sync",  // S_ML_SENT
    "Zu viel Post, warte kurz",  // S_ML_FULL
    "Genug Besuche heute",  // S_ML_LIMIT
    "Von %s:",  // S_ML_FROM_CARD_FMT
    "%s schickt dir:",  // S_ML_FROM_GIFT_FMT
    "%s schickt %s zu Besuch!",  // S_ML_VISITED_FMT
    "Ein Geschenk ist zur\201ck im Beutel",  // S_ML_BACK
    "Tippen: \224ffnen",  // S_ML_TAP
    "Hallo!",  // S_PH_HELLO
    "Fehlst mir!",  // S_PH_MISS
    "Spielen wir!",  // S_PH_PLAY
    "Bis morgen!",  // S_PH_TOMORROW
    "Guten Morgen!",  // S_PH_MORNING
    "Tr\204um sch\224n!",  // S_PH_DREAMS
    "Danke sch\224n!",  // S_PH_THANKS
    "Du schaffst das!",  // S_PH_CHEER
    "Frohen Geburtstag!",  // S_PH_BIRTHDAY
    "Toller Tag heute!",  // S_PH_HAPPY
    "Heute Schach gewonnen!",  // S_PH_CHESS
    "Entwicklung geschafft!",  // S_PH_EVOLVED
    "BACKUP",  // S_BACKUP
    "SPEICHERN",  // S_BK_SAVE
    "Neues Backup machen?",  // S_BK_SAVE_Q
    "Backup fertig",  // S_BK_SAVED
    "Backup-Fehler",  // S_BK_FAIL
    "BELOHNUNG",  // S_REWARD_BANNER
    "+%u Pkt. (heute %u)",  // S_REWARD_FMT
    "Hockey +%u  Belohnung +%u",  // S_BOOK_EXTRA_FMT
    "Im Schlaf keine Entwicklung",  // S_EVO_ASLEEP
    "Die n\204chste Form ist auf der Farm",  // S_EVO_FARM
    "Stadt ge\204ndert",  // S_PLACE_OK
    "Stadt unbekannt",  // S_PLACE_BAD
    "AUSDAUERTRANK",  // S_ITEM_POTION_END
    "LAUT",  // S_VOL_HIGH
    "MITTEL",  // S_VOL_MED
    "LEISE",  // S_VOL_LOW
    "%uh %umin bis Lv.%u",  // S_NEXT_LVL_H_FMT
    "Erst WI-FI einrichten",  // S_ML_NO_WIFI
    "Registriere 10 Pok\202mon aus",  // S_UNLOCK_EASY_HINT
    "MINZE",  // S_ITEM_MINT
    "Eins ist schon auf der Farm",  // S_FARM_HAS_ONE
    "TAUSCHEN",  // S_FR_TRADE
    "Farm-Pok\202mon tauschen",  // S_FR_TRADE_SUB
    "%s will tauschen:",  // S_FR_TRADE_IN_FMT
    "Tauschen!",  // S_FR_TRADE_GO
    "Du bekommst %s!",  // S_FR_TRADE_GOT_FMT
    "Diesmal kein Tausch",  // S_FR_TRADE_NO
    "%s hat es schon",  // S_FR_TRADE_HAS_FMT
    "W\204hle ein anderes",  // S_FR_TRADE_SAME
    "SCHILLER-BONBON",  // S_ITEM_SHINY_CANDY
    "%s schillert jetzt!",  // S_SHINY_NOW_FMT
    "Keine Schillerfarben",  // S_NO_SHINY_ART
    "Einladen",  // S_G_INVITE
    "Bereit zum Einladen",  // S_G_READY
    "%s: bis %u Uhr",  // S_G_WAIT_FMT
    "Warte auf %s",  // S_G_LATE_FMT
    "%s ist zu Gast",  // S_G_STAYING_FMT
    "%s kommt sp\204ter",  // S_G_DECLINED_FMT
    "Wieder in %u Std.",  // S_G_AGAIN_FMT
    "%s unterwegs",  // S_G_TRAVEL_FMT
    "%s: noch %u Std.",  // S_G_AT_FMT
    "%s ist bei %s",  // S_G_AWAY_FMT
    "Ein ganzer Tag",  // S_G_STAY
    "\232bernachten",  // S_G_NIGHT
    "Ein Arbeitstag",  // S_G_WORK
    "Heute %u Uhr zur\201ck",  // S_G_TODAY_FMT
    "Morgen %u Uhr zur\201ck",  // S_G_TOMORROW_FMT
    "\232bermorgen um %u Uhr zur\201ck",  // S_G_LATER_FMT
    "Ab %u Uhr",  // S_G_FROM_FMT
    "%s einladen?",  // S_G_ASK_FMT
    "%s l\204dt dein Pok\202mon ein!",  // S_G_INVITED_FMT
    "Ausw\204hlen",  // S_G_PICK
    "N\204chstes Mal",  // S_G_NEXT_TIME
    "%s zu %s schicken?",  // S_G_GO_FMT
    "Neuen Partner w\204hlen",  // S_G_NEW_COMP
    "Partner vom Hof n\224tig",  // S_G_NEED_COMP
    "Von %s kommt %s zu Besuch!",  // S_GS_WELCOME
    "Tsch\201ss!",  // S_GS_BYE
    "Ich warte auf einen Freund",  // S_GS_WAIT
    "Bin wieder da!",  // S_GS_BACK
    "Wir haben %u Tore erzielt!",  // S_GS_GOALS
    "Kleine Betten mit Nachtlicht!",  // S_GS_BEDS
    "Wir haben %u Steine gelegt!",  // S_GS_BRICKS
    "GO PLUS",  // S_HUB_PGO
    "Fangen und drehen",  // S_HUB_PGO_HINT
    "AN",  // S_PGO_ON
    "AUS",  // S_PGO_OFF
    "Aus",  // S_PGO_ST_OFF
    "Keine SD-Karte",  // S_PGO_ST_NO_SD
    "secrets.csv fehlt",  // S_PGO_ST_NO_SECRETS
    "Bluetooth-Fehler",  // S_PGO_ST_FAILED
    "Pause (Freunde)",  // S_PGO_ST_PAUSED
    "Warte aufs Handy",  // S_PGO_ST_WAITING
    "Koppeln...",  // S_PGO_ST_HANDSHAKE
    "Verbunden",  // S_PGO_ST_CONNECTED
    "Gef. %u Gedr. %u Weg %u",  // S_PGO_TODAY_FMT
    "Punkte %u/%u  Items %u/%u",  // S_PGO_PTS_FMT
    "Aus in %u:%02u ohne Handy",  // S_PGO_IDLE_FMT
    "Braucht mehr Akku",  // S_PGO_BATTERY
    "GO Plus aus: kein Handy",  // S_PGO_AUTO_OFF
    "GO Plus fand %s!",  // S_PGO_ITEM_FMT
    "Auf zum Fangen!",  // S_SAY_PGO_HI
    "Die Tasche ist voll!",  // S_SAY_PGO_BAG
    "Kein Platz mehr!",  // S_SAY_PGO_BOX
    "Keine B\204lle mehr!",  // S_SAY_PGO_BALLS
    "%u gefangen, %u gedreht!",  // S_SAY_PGO_AWAY_FMT
    "Schritte +%u GO+ +%u Sonst +%u",  // S_BOOK_IN_PGO_FMT
  },
  // ---------------- IT ----------------
  {
    "Si evolve!",  // S_EVOLVING
    "Gnam gnam!",  // S_EATING
    "Gli piace!",  // S_LIKES
    "Ha fame!",  // S_HUNGRY
    "Vuole un bagno!",  // S_NEEDS_BATH
    "Esausto...",  // S_EXHAUSTED
    "Triste...",  // S_SAD
    "Un po' cicciotto...",  // S_CHUBBY
    "E' SHINY!!",  // S_IS_SHINY
    "E' felice",  // S_HAPPY
    "GRAZIE! Ci vediamo al ranch",  // S_FAREWELL
    "E' scappato...",  // S_RUNAWAY
    "Ciao! Saluta",  // S_GOODBYE
    "UOVO",  // S_EGG_HDR
    "Uovo leggendario!?",  // S_EGG_LEGEND
    "Uovo raro!",  // S_EGG_RARE
    "Tocca l'uovo...",  // S_EGG_TOUCH
    "Si muove!",  // S_EGG_MOVES
    "Ci siamo quasi!",  // S_EGG_ALMOST
    "POK\220DEX %u/1025",  // S_POKEDEX_FMT
    "%s%s Lv.%u",  // S_NAME_FMT
    "Liberare %s?",  // S_RELEASE_FMT
    "SI",  // S_YES
    "NO",  // S_NO
    "OPZIONI",  // S_SET_TIME
    "scorri su: torna",  // S_CLOCK_CANCEL
    "Lingua",  // S_LANG_LABEL
    "MEDAGLIA!",  // S_MEDAL_BANNER
    "GRANDE!",  // S_GREAT
    "SERIE %u GIORNI!",  // S_STREAK_DAYS_FMT
    "SERIE %u  rec %u",  // S_STREAK_FMT
    "LEG",  // S_VIN
    "ETA %lu giorni",  // S_INFO_FMT
    "tocca il nome: rinomina",  // S_RENAME_HINT
    "ABILITA",  // S_BATTLE
    "FOR",  // S_STAT_ATK
    "RES",  // S_STAT_DEF
    "VEL",  // S_STAT_SPE
    "PES",  // S_STAT_WGT
    "MEDAGLIE %d/%d",  // S_MEDALS_FMT
    "tocca: indietro",  // S_BACK
    "NOME:",  // S_NAME
    "tocca: torna",  // S_DETAIL_BACK
    "CIB",  // S_BAR_FOOD
    "GIO",  // S_BAR_JOY
    "ENE",  // S_BAR_ENE
    "IGI",  // S_BAR_HYG
    "PROGRESSI",  // S_PROGRESS
    "Lv.%u",  // S_LVL_FMT
    "%u min per Lv.%u",  // S_NEXT_LVL_FMT
    "EVOLUZIONE",  // S_EVO_LABEL
    "Forma finale",  // S_FINAL_FORM
    "Pronto a evolvere!",  // S_EVO_READY
    "Tutto a 40 per evolvere",  // S_EVO_BLOCKED
    "Evolve tra %ug %uh",  // S_EVO_IN_FMT
    "Disattenzioni: %u",  // S_MISTAKES_FMT
    "AUD ON",  // S_SND_ON
    "AUD OFF",  // S_SND_OFF
    "EVOLVI",  // S_EVO_TAP
    "%s vuole riposarsi",  // S_FAREWELL_BTN
    "%s si sente abbandonato...",  // S_RUNAWAY_BTN
    "Evolvere?",  // S_EVO_Q
    "Mantieni forma",  // S_EVO_KEEP
    "Mandarlo al ranch?",  // S_FAR_Q
    "Al ranch",  // S_FAR_GO
    "Restare insieme",  // S_FAR_STAY
    "Scegli l'iniziale",  // S_CHOOSE_STARTER
    "Senza sprite",  // S_NO_SPRITES
    "Caricali sulla SD",  // S_LOAD_SPRITES
    "Sta male...",  // S_SICK
    "Tieni",  // S_COLLECT
    "Libera",  // S_RELEASE
    "RANCH %u",  // S_FARM_FMT
    "Il ranch \212 vuoto",  // S_FARM_EMPTY
    "Scambia",  // S_SWAP
    "Prima schiudi l'uovo",  // S_HATCH_FIRST
    "Si va al ranch!",  // S_TO_FARM
    "Serve una scheda SD",  // S_NEED_SD
    "KANTO",  // S_REGION_1
    "JOHTO",  // S_REGION_2
    "HOENN",  // S_REGION_3
    "SINNOH",  // S_REGION_4
    "UNIMA",  // S_REGION_5
    "KALOS",  // S_REGION_6
    "ALOLA",  // S_REGION_7
    "GALAR",  // S_REGION_8
    "PALDEA",  // S_REGION_9
    "NEGOZIO  %ld",  // S_SHOP_FMT
    "ZAINO",  // S_BAG
    "DOLCETTO",  // S_ITEM_CANDY
    "MEDICINA",  // S_ITEM_MEDICINE
    "POZIONE FOR",  // S_ITEM_POTION_STR
    "POZIONE VEL",  // S_ITEM_POTION_SPD
    "AMULETO",  // S_ITEM_SHINY_CHARM
    "UOVO",  // S_ITEM_EGG_COMMON
    "UOVO RARO",  // S_ITEM_EGG_RARE
    "UOVO LEGGENDA",  // S_ITEM_EGG_LEGEND
    "Comprato!",  // S_BOUGHT
    "Non bastano i punti",  // S_NO_POINTS
    "Finito - al negozio",  // S_NONE_LEFT
    "Fatto!",  // S_USED
    "Gi\205 al massimo",  // S_MAXED
    "Sta bene",  // S_NOT_SICK
    "Per il prossimo uovo",  // S_CHARM_AUTO
    "Solo senza Pok\202mon",  // S_EGG_NEED_EMPTY
    "Senza Pok\202mon",  // S_NO_PARTNER
    "Scegli un uovo",  // S_PICK_EGG
    "NEGOZIO",  // S_GO_SHOP
    "%u partite %u vinte",  // S_REPORT_FMT
    "+%ld punti",  // S_REPORT_PTS_FMT
    "Nuovo record!",  // S_REPORT_BEST
    "WI-FI",  // S_WIFI_SETUP
    "Telefono: Wi-Fi TamaPoke",  // S_WIFI_HINT1
    "apri 192.168.4.1",  // S_WIFI_HINT2
    "Wi-Fi salvato",  // S_WIFI_SAVED
    "Carico partite...",  // S_SYNCING
    "Sinc. fallita",  // S_SYNC_FAIL
    "Buon anno!",  // S_HOL_NEWYEAR
    "Buon Capodanno lunare!",  // S_HOL_CNY
    "Festa delle Lanterne!",  // S_HOL_LANTERN
    "Buon San Valentino!",  // S_HOL_VALENTINE
    "Buona Pasqua!",  // S_HOL_EASTER
    "Festa della mamma!",  // S_HOL_MOTHER
    "Festa delle Barche Drago!",  // S_HOL_DRAGONBOAT
    "Festa del pap\205!",  // S_HOL_FATHER
    "Festa del Canada!",  // S_HOL_CANADA
    "Festa di met\205 autunno!",  // S_HOL_MIDAUTUMN
    "Buon Ringraziamento!",  // S_HOL_THANKSGIVING
    "Buon Halloween!",  // S_HOL_HALLOWEEN
    "Buon Natale!",  // S_HOL_CHRISTMAS
    "Buon compleanno %s!",  // S_HOL_BIRTHDAY
    "%s COMPLETATO!",  // S_REGION_DONE_FMT
    "+%d punti  Uovo shiny!",  // S_REGION_REWARD_FMT
    "LEGGENDA SHINY",  // S_ITEM_EGG_REGION
    "Adora la pioggia!",  // S_WX_LIKE_RAIN
    "Odia la pioggia...",  // S_WX_HATE_RAIN
    "Neve! Evviva!",  // S_WX_LIKE_SNOW
    "Brr... che freddo",  // S_WX_COLD
    "Che bel sole!",  // S_WX_LIKE_SUN
    "PASSI OGGI %lu",  // S_STEPS_FMT
    "ALBUM",  // S_ALBUM
    "ALBUM %d",  // S_ALBUM_FMT
    "Nessun ricordo",  // S_ALBUM_EMPTY
    "A riposo al ranch",  // S_END_FAREWELL
    "Scappato",  // S_END_RUNAWAY
    "Liberato",  // S_END_RELEASE
    "Al ranch",  // S_END_FARM
    "Tranquillo",  // S_NAT_EASY
    "Goloso",  // S_NAT_GLUTTON
    "Giocoso",  // S_NAT_PLAYFUL
    "Pulito",  // S_NAT_TIDY
    "Pigro",  // S_NAT_LAZY
    "Buongiorno!",  // S_SAY_MORNING
    "Che sonno...",  // S_SAY_NIGHT
    "Voglio una bacca...",  // S_SAY_HUNGRY
    "Un bagnetto?",  // S_SAY_DIRTY
    "Gioca con me!",  // S_SAY_BORED
    "Sono stanco...",  // S_SAY_TIRED
    "Hai vinto %u partite!",  // S_SAY_CHESS_WIN_FMT
    "Belle partite ieri!",  // S_SAY_CHESS_PLAYED
    "Ti adoro, %s!",  // S_SAY_LOVE
    "Ciao!",  // S_SAY_HI
    "Il pancino brontola",  // S_SAY_GLUTTON
    "Giochiamo!",  // S_SAY_PLAYFUL
    "Mi piace stare pulito",  // S_SAY_TIDY
    "Ancora cinque minuti",  // S_SAY_LAZY
    "Che bella giornata",  // S_SAY_EASY
    "Fiocco",  // S_ACC_BOW
    "Fiore",  // S_ACC_FLOWER
    "Basco",  // S_ACC_CAP
    "Capp. strega",  // S_ACC_WITCH
    "Cilindro",  // S_ACC_TOPHAT
    "Corona",  // S_ACC_CROWN
    "ACCESSORI",  // S_ACCESSORIES
    "COMPRATO",  // S_OWNED
    "INDOSSATO",  // S_WEARING
    "Indossato!",  // S_PUT_ON
    "Tolto",  // S_TAKE_OFF
    "%s \212 in visita!",  // S_VISIT_FMT
    "Nessun backup",  // S_NO_BACKUP
    "Ripristinare il backup?",  // S_RESTORE_Q
    "Ripristino...",  // S_RESTORING
    "Che bello~",  // S_SAY_STROKE
    "RACCOLTO!",  // S_HARVEST
    "+%u punti",  // S_HARVEST_PTS_FMT
    "Ehehe~",  // S_SAY_HEAD
    "Ih ih ih!",  // S_SAY_BELLY
    "Ahah, che solletico!",  // S_SAY_TICKLE
    "Ehi, smettila!",  // S_SAY_ANNOYED
    "Uiii!",  // S_SAY_SPIN
    "Buono!",  // S_SAY_YUM
    "Che gioia!",  // S_SAY_FUN
    "*stiracchio*",  // S_SAY_STRETCH
    "Ho preso la medicina!",  // S_SAY_SELFMED
    "POZIONE EVO",  // S_ITEM_POTION_EVO
    "Non serve ora",  // S_CANT_USE
    "BLOCCATA",  // S_REGION_LOCKED
    "Registra i Pok\202mon delle uova di",  // S_UNLOCK_HINT
    "NUOVA REGIONE!",  // S_REGION_UNLOCK
    "energia cala %u%% pi\227 piano",  // S_FX_STA_FMT
    "gioia cala %u%% pi\227 piano",  // S_FX_VIT_FMT
    "si ammala %u%% in meno",  // S_FX_RES_FMT
    "%u/%u",  // S_DATE_FMT
    "DOM",  // S_WD_0
    "LUN",  // S_WD_1
    "MAR",  // S_WD_2
    "MER",  // S_WD_3
    "GIO",  // S_WD_4
    "VEN",  // S_WD_5
    "SAB",  // S_WD_6
    "DATI",  // S_STATS
    "Cresciuti",  // S_ST_RAISED
    "Pok\202dex",  // S_ST_DEX
    "Shiny",  // S_ST_SHINY
    "Regioni aperte",  // S_ST_UNLOCKED
    "Regioni finite",  // S_ST_DONE
    "Miglior serie",  // S_ST_STREAK
    "Medaglie",  // S_ST_MEDALS
    "Passi",  // S_ST_STEPS
    "Punti scacchi",  // S_ST_CHESS
    "Ranch",  // S_ST_FARM
    "tocca: apri",  // S_TAP_OPEN
    "AGGIORNA",  // S_SYNC_NOW
    "Niente di nuovo",  // S_SYNC_NONE
    "e il nome chess.com",  // S_WIFI_HINT3
    "Metti nome chess.com in WI-FI",  // S_NEED_CHESS
    "10.000 passi! +10 punti",  // S_SAY_STEP_BONUS
    "ATTIVITA",  // S_HUB_TITLE
    "TORNEO",  // S_HUB_SPORTS
    "Vinci una Megapietra",  // S_HUB_SPORTS_HINT
    "Dorme...",  // S_ASLEEP
    "scorri a dx: indietro",  // S_SWIPE_R_BACK
    "MEGAPIETRA",  // S_ITEM_MEGA_STONE
    "MEGA %s%s",  // S_MEGA_NAME_FMT
    "Nessuna Mega",  // S_MEGA_NO_FORM
    "E' gi\205 Mega",  // S_MEGA_ALREADY
    "MEGAEVOLUTO!",  // S_SAY_MEGA
    "Tornato normale",  // S_SAY_MEGA_END
    "CORSA 100m",  // S_EV_SPRINT
    "OSTACOLI",  // S_EV_HURDLES
    "NUOTO 50m",  // S_EV_SWIM
    "SALTO LUNGO",  // S_EV_LONGJUMP
    "SALTO ALTO",  // S_EV_HIGHJUMP
    "Serve velocit\205",  // S_HOW_SPRINT
    "Velocit\205 e salto",  // S_HOW_HURDLES
    "Velocit\205 e fiato",  // S_HOW_SWIM
    "Forza e velocit\205",  // S_HOW_LONGJUMP
    "Serve forza",  // S_HOW_HIGHJUMP
    "tocca: inizia",  // S_TAP_START
    "VIA!",  // S_GO
    "ORO!",  // S_GOLD
    "ARGENTO",  // S_SILVER
    "BRONZO",  // S_BRONZE
    "Megapietra vinta!",  // S_GOT_STONE
    "Pietra di oggi gi\205 vinta",  // S_STONE_TODAY
    "%u,%u s",  // S_SECS_FMT
    "%u,%02u m",  // S_METERS_FMT
    "vs %s e %s",  // S_VS_FMT
    "Stanchissimo",  // S_TOO_TIRED
    "TU",  // S_YOU
    "Bonus: Elettro/Lotta",  // S_BONUS_SPRINT
    "Bonus: Lotta/Coleottero",  // S_BONUS_HURDLES
    "Bonus: Acqua/Ghiaccio",  // S_BONUS_SWIM
    "Bonus: Lotta/Volante",  // S_BONUS_LONGJUMP
    "Bonus: Volante/Psico",  // S_BONUS_HIGHJUMP
    "Tu +%u%%",  // S_BONUS_UP_FMT
    "Tu -%u%%",  // S_BONUS_DOWN_FMT
    "Nell'erba: ",  // S_GRASS_FOUND
    "Codice passi tel.",  // S_ST_PHONE
    "PESI",  // S_EV_LIFT
    "SCALATA",  // S_EV_CLIMB
    "TUFFI",  // S_EV_DIVE
    "PATTINI",  // S_EV_SKATE
    "FIACCOLA",  // S_EV_TORCH
    "CAMPESTRE",  // S_EV_TRAIL
    "Serve forza",  // S_HOW_LIFT
    "Forza e velocit\205",  // S_HOW_CLIMB
    "Serve tecnica",  // S_HOW_DIVE
    "Serve velocit\205",  // S_HOW_SKATE
    "Serve fiato",  // S_HOW_TORCH
    "Un po' di tutto",  // S_HOW_TRAIL
    "Bonus: Lotta/Acciaio/Roccia",  // S_BONUS_LIFT
    "Bonus: Roccia/Terra/Coleottero",  // S_BONUS_CLIMB
    "Bonus: Acqua/Psico/Volante",  // S_BONUS_DIVE
    "+ Ghiaccio/Folletto",  // S_BONUS_SKATE
    "Bonus: Fuoco/Drago",  // S_BONUS_TORCH
    "Bonus: Buio/Spettro/Veleno",  // S_BONUS_TRAIL
    "%u kg",  // S_KG_FMT
    "%u,%u punti",  // S_PTS_FMT
    "%u:%02u",  // S_MINSEC_FMT
    "SFIDE",  // S_GYMS
    "SFIDE %s",  // S_GYMS_TITLE_FMT
    "Medaglie %u/8",  // S_BADGES_FMT
    "LEGA",  // S_LEAGUE
    "CAMPIONE",  // S_CHAMPION
    "scorri: regioni",  // S_GYMS_HINT
    "Prima vinci 8 medaglie",  // S_LEAGUE_LOCKED
    "Gi\205 provato oggi",  // S_GYM_TRIED
    "Vinci la medaglia prima",  // S_GYM_NEED_BADGE
    "Servono 2 al ranch",  // S_NEED_FARM2
    "Superquattro",  // S_ELITE
    "Campione",  // S_CHAMP_ROLE
    "SFIDA",  // S_CHALLENGE
    "RIVINCITA",  // S_REMATCH
    "SCEGLI 2",  // S_PICK_TWO
    "AVANTI",  // S_NEXT
    "SQUADRA",  // S_LINEUP
    "Tocca i tuoi: scambia",  // S_LINEUP_HINT
    "INIZIA",  // S_START
    "%s  Turno %u/3",  // S_ROUND_FMT
    "Hai vinto!",  // S_ROUND_WON
    "Hai perso",  // S_ROUND_LOST
    "tocca: continua",  // S_TAP_NEXT
    "Ecco la %s!",  // S_GOT_BADGE_FMT
    "In pi\227: %s",  // S_ALSO_GOT_FMT
    "Hai perso. Riprova domani",  // S_GYM_LOST
    "CAMPIONE!",  // S_LEAGUE_WON
    "Lega finita. Riprova domani",  // S_LEAGUE_LOST
    "Normale",  // S_TY_NORMAL
    "Fuoco",  // S_TY_FIRE
    "Acqua",  // S_TY_WATER
    "Erba",  // S_TY_GRASS
    "Elettro",  // S_TY_ELECTRIC
    "Ghiac.",  // S_TY_ICE
    "Lotta",  // S_TY_FIGHTING
    "Veleno",  // S_TY_POISON
    "Terra",  // S_TY_GROUND
    "Volante",  // S_TY_FLYING
    "Psico",  // S_TY_PSYCHIC
    "Coleo.",  // S_TY_BUG
    "Roccia",  // S_TY_ROCK
    "Spettro",  // S_TY_GHOST
    "Drago",  // S_TY_DRAGON
    "Buio",  // S_TY_DARK
    "Acciaio",  // S_TY_STEEL
    "Folletto",  // S_TY_FAIRY
    "%u medaglie",  // S_BADGES_TOTAL_FMT
    "GIOCHI",  // S_HUB_FUN
    "Pesca, orto, scavi...",  // S_HUB_FUN_HINT
    "GIOCHI  %ld",  // S_FUN_TITLE_FMT
    "FRUTTETO",  // S_FUN_GARDEN
    "PESCA",  // S_FUN_FISH
    "MINIERA",  // S_FUN_MINE
    "TESORO",  // S_FUN_QUEST
    "Erba Coleot. Terra Veleno Folletto",  // S_NEED_GARDEN
    "Serve Acqua Ghiaccio Drago",  // S_NEED_FISH
    "Serve Roccia Acciaio Lotta Fuoco",  // S_NEED_MINE
    "Norm. Vol. Elettro Psico Spettro Buio",  // S_NEED_QUEST
    "%u adatti",  // S_FUN_WHO_FMT
    "%u punti",  // S_PTS_COST_FMT
    "Vinto a scacchi: doppia fortuna!",  // S_LUCK_WON
    "Scacchi giocati: +1 premio",  // S_LUCK_PLAYED
    "Gli scacchi portano fortuna",  // S_LUCK_NONE
    "CHI VA?",  // S_WHO_GOES
    "A caccia di tesori",  // S_AWAY
    "Mancano %u min",  // S_MIN_LEFT_FMT
    "Mancano %u h",  // S_HOURS_LEFT_FMT
    "%u maturi",  // S_RIPE_FMT
    "Tornato! Ritira",  // S_QUEST_BACK
    "PIANTA",  // S_PLANT
    "ANNAFFIA",  // S_WATER
    "RACCOLTO",  // S_REAP
    "Annaffiato",  // S_WATERED
    "Maturo!",  // S_RIPE
    "Ora non impostata",  // S_TIME_UNSET
    "LANCIA",  // S_CAST
    "Aspetta il pesce...",  // S_WAIT_BITE
    "Ora! Tocca!",  // S_BITE
    "Bella presa!",  // S_GREAT_CATCH
    "Solo un pesciolino",  // S_SMALL_CATCH
    "SCAVA",  // S_DIG
    "Tocca la roccia!",  // S_TAP_ROCK
    "PARTI",  // S_GO_OUT
    "Torna tra 1 ora",  // S_BACK_IN_HOUR
    "RITIRA",  // S_CLAIM
    "Qualcuno \212 gi\205 fuori",  // S_QUEST_BUSY
    "Hai preso",  // S_LOOT
    "FRUTTO FOR",  // S_ITEM_FRUIT_STA
    "FRUTTO RES",  // S_ITEM_FRUIT_RES
    "FRUTTO VEL",  // S_ITEM_FRUIT_VIT
    "FRUTTO D'ORO",  // S_ITEM_FRUIT_GOLD
    "PESCE",  // S_ITEM_FISH
    "PERLA",  // S_ITEM_PEARL
    "MEGAFRAMMENTO",  // S_ITEM_SHARD
    "UOVO ACQUA",  // S_ITEM_EGG_WATER
    "UOVO FOSSILE",  // S_ITEM_EGG_FOSSIL
    "Pieno per oggi: solo merenda",  // S_FRUIT_FULL
    "10 frammenti = 1 Megapietra",  // S_SHARD_AUTO
    "FOR +3",  // S_FRUIT_STA_UP
    "RES +3",  // S_FRUIT_RES_UP
    "VEL +3",  // S_FRUIT_VIT_UP
    "Tutto +3, che gioia!",  // S_FRUIT_GOLD_UP
    "Felicissimo!",  // S_PEARL_HAPPY
    "Gnam, che sazio!",  // S_FISH_YUM
    "RANCH",  // S_HUB_FARM
    "%u Pok\202mon",  // S_FARM_SUB_FMT
    "RIPRISTINA",  // S_RESTORE
    "x%u",  // S_OWN_FMT
    "Forte in: %s, %s",  // S_GOOD_AT_FMT
    "PS %u  ATT %u  DIF %u  VEL %u",  // S_BASE_FMT
    "FOR %u  RES %u  VEL %u",  // S_TRAIN_FMT
    "Prova altri Pok\202mon,",  // S_GYM_TIP1
    "o allena con i frutti",  // S_GYM_TIP2
    "Palestre",  // S_ST_BADGES
    "Titoli Lega",  // S_ST_CHAMP
    "Scoperte",  // S_ST_FUN
    "%u h",  // S_HOURS_FMT
    "%u min",  // S_MINS_FMT
    "Compri a %u punti?",  // S_BUY_FOR_FMT
    "Spendi %u punti?",  // S_SPEND_Q_FMT
    "PUNTI  %ld",  // S_BOOK_FMT
    "Questa sett.",  // S_THIS_WEEK
    "Scacchi +%u (vinte %u)",  // S_BOOK_CHESS_FMT
    "Passi +%u  Altro +%u",  // S_BOOK_IN_FMT
    "Spesa -%u  Giochi -%u",  // S_BOOK_OUT_FMT
    "Sett. scorsa: +%u  -%u",  // S_BOOK_LAST_FMT
    "Punti soprattutto dagli scacchi!",  // S_BOOK_CHESS_TOP
    "Gioca a scacchi: pi\227 punti",  // S_BOOK_MORE_CHESS
    "SETT. SCORSA",  // S_WEEK_BANNER
    "Scacchi +%u, spesi %u",  // S_WEEK_SUM_FMT
    "HOCKEY",  // S_HOCKEY_BANNER
    "%u min oggi, +%u punti",  // S_HOCKEY_FMT
    "%u min oggi (massimo raggiunto)",  // S_HOCKEY_MAX_FMT
    "AMICI",  // S_HUB_LINK
    "Avvicina i TamaPoke",  // S_HUB_LINK_HINT
    "Cerco amici...",  // S_LINK_WAITING
    "Ancora nessuno",  // S_LINK_NOBODY
    "Tocca: amicizia",  // S_LINK_TAP
    "Amico, connesso",  // S_LINK_FRIEND_OK
    "Amico",  // S_LINK_FRIEND
    "Ricollega",  // S_LINK_REPAIR
    "Lontano",  // S_LINK_FAR
    "Da aggiornare",  // S_LINK_UPDATE
    "Chi alleva %s",  // S_LINK_ASK_FMT
    "Fare amicizia?",  // S_LINK_ASK2
    "vuole fare amicizia",  // S_LINK_ASKED2
    "Aspetto il SI...",  // S_LINK_WAIT_YES
    "Uguale su entrambi?",  // S_LINK_CODE_HINT
    "Amicizia con %s!",  // S_LINK_DONE_FMT
    "Non ha funzionato, riprova",  // S_LINK_FAIL
    "Ha detto di no",  // S_LINK_SAID_NO
    "Ricollegare?",  // S_LINK_REPAIR_Q
    "Lista amici piena",  // S_LINK_FULL
    "GIOCA",  // S_FR_PLAY
    "Saltate insieme",  // S_FR_PLAY_SUB
    "REGALO",  // S_FR_GIFT
    "Dal tuo zaino",  // S_FR_GIFT_SUB
    "GARA",  // S_FR_RACE
    "Prove del torneo",  // S_FR_RACE_SUB
    "SFIDA",  // S_FR_GYM
    "Tu 2 + amico 1",  // S_FR_GYM_SUB
    "FOTO",  // S_FR_PHOTO
    "%u finora",  // S_FR_PHOTO_SUB_FMT
    "Amico da aggiornare",  // S_FR_OLD
    "Toccate i vostri Pok\202mon!",  // S_FR_HIFIVE_HINT
    "Batti cinque!",  // S_FR_HIFIVE
    "Che regalo?",  // S_FR_GIFT_PICK
    "Lo zaino \212 vuoto",  // S_FR_GIFT_EMPTY
    "Vuoi regalarlo?",  // S_FR_GIFT_Q
    "Aspetto l'amico...",  // S_FR_GIFT_WAIT
    "%s ti manda",  // S_FR_GIFT_IN_FMT
    "%s. Lo prendi?",  // S_FR_GIFT_IN2_FMT
    "Regalo consegnato!",  // S_FR_GIFT_SENT
    "Non preso: torna nello zaino",  // S_FR_GIFT_BACK
    "Ricevi %s!",  // S_FR_GIFT_GOT_FMT
    "%s vuole gareggiare",  // S_FR_RACE_IN_FMT
    "%s: sfida insieme",  // S_FR_GYM_IN_FMT
    "%s - si va?",  // S_FR_GO_Q_FMT
    "Aspetto il tuo amico...",  // S_FR_WAIT_FRIEND
    "Il tuo amico \212 occupato",  // S_FR_BUSY
    "Il suo Pok\202mon non pu\225 ora",  // S_FR_CANT
    "L'amico \212 andato via",  // S_FR_GONE
    "Scegline 1 dal ranch",  // S_PICK_ONE
    "Vinto insieme!",  // S_FR_WON
    "Perso stavolta",  // S_FR_LOST
    "Nessuna foto",  // S_FR_NO_PHOTOS
    "Corri!",  // S_FR_RUN
    "Prendi!",  // S_FR_CATCH
    "Balla!",  // S_FR_DANCE
    "VICINI",  // S_LINK_TITLE
    "Incontri e posta",  // S_HUB_FRIENDS_SUB
    "Visite, posta, regali",  // S_ML_READY
    "Prima incontratevi",  // S_ML_NEED_MEET
    "Nessun amico",  // S_ML_NO_FRIENDS
    "AGGIORNA",  // S_ML_SYNC
    "Invio tra poco",  // S_ML_SYNCING
    "VISITA",  // S_ML_VISIT
    "Manda il tuo Pok\202mon",  // S_ML_VISIT_SUB
    "CARTOLINA",  // S_ML_CARD
    "Un postino la porta",  // S_ML_CARD_SUB
    "REGALO",  // S_ML_GIFT
    "%u in viaggio",  // S_ML_ONWAY_FMT
    "Scegli il postino",  // S_ML_PICK_MSGR
    "Cosa scrivi?",  // S_ML_PICK_PHRASE
    "Scegli un disegno",  // S_ML_PICK_STICKER
    "%s fa da postino",  // S_ML_CARRIES_FMT
    "Spedire?",  // S_ML_SEND_Q
    "Visitare %s?",  // S_ML_VISIT_Q_FMT
    "Spedito! Arriva al prossimo invio",  // S_ML_SENT
    "Troppa posta, aspetta un po'",  // S_ML_FULL
    "Basta visite per oggi",  // S_ML_LIMIT
    "Da %s:",  // S_ML_FROM_CARD_FMT
    "%s ti manda:",  // S_ML_FROM_GIFT_FMT
    "Da %s: %s ti fa visita!",  // S_ML_VISITED_FMT
    "Un regalo \212 tornato nello zaino",  // S_ML_BACK
    "Tocca: apri",  // S_ML_TAP
    "Ciao!",  // S_PH_HELLO
    "Mi manchi!",  // S_PH_MISS
    "Giochiamo!",  // S_PH_PLAY
    "A domani!",  // S_PH_TOMORROW
    "Buongiorno!",  // S_PH_MORNING
    "Sogni d'oro!",  // S_PH_DREAMS
    "Grazie!",  // S_PH_THANKS
    "Ce la puoi fare!",  // S_PH_CHEER
    "Buon compleanno!",  // S_PH_BIRTHDAY
    "Che bella giornata!",  // S_PH_HAPPY
    "Vinto a scacchi oggi!",  // S_PH_CHESS
    "Ho un Pok\202mon evoluto!",  // S_PH_EVOLVED
    "BACKUP",  // S_BACKUP
    "SALVA ORA",  // S_BK_SAVE
    "Fare un nuovo backup?",  // S_BK_SAVE_Q
    "Backup salvato",  // S_BK_SAVED
    "Backup fallito",  // S_BK_FAIL
    "PREMIO",  // S_REWARD_BANNER
    "+%u punti (%u oggi)",  // S_REWARD_FMT
    "Hockey +%u  Premio +%u",  // S_BOOK_EXTRA_FMT
    "Non evolve mentre dorme",  // S_EVO_ASLEEP
    "La sua evoluzione \212 al ranch",  // S_EVO_FARM
    "Citt\205 salvata",  // S_PLACE_OK
    "Citt\205 non trovata",  // S_PLACE_BAD
    "POZIONE RES",  // S_ITEM_POTION_END
    "ALTO",  // S_VOL_HIGH
    "MEDIO",  // S_VOL_MED
    "BASSO",  // S_VOL_LOW
    "%uh %umin per Lv.%u",  // S_NEXT_LVL_H_FMT
    "Prima imposta il WI-FI",  // S_ML_NO_WIFI
    "Registra 10 Pok\202mon di",  // S_UNLOCK_EASY_HINT
    "MENTA",  // S_ITEM_MINT
    "Ce n'\212 gi\205 uno al ranch",  // S_FARM_HAS_ONE
    "SCAMBIA",  // S_FR_TRADE
    "Pok\202mon del ranch",  // S_FR_TRADE_SUB
    "%s vuole scambiare:",  // S_FR_TRADE_IN_FMT
    "Scambia!",  // S_FR_TRADE_GO
    "Hai ricevuto %s!",  // S_FR_TRADE_GOT_FMT
    "Niente scambio stavolta",  // S_FR_TRADE_NO
    "%s ce l'ha gi\205",  // S_FR_TRADE_HAS_FMT
    "Scegline un altro",  // S_FR_TRADE_SAME
    "CARAMELLA SHINY",  // S_ITEM_SHINY_CANDY
    "%s ora \212 cromatico!",  // S_SHINY_NOW_FMT
    "Niente colori cromatici",  // S_NO_SHINY_ART
    "Invita a casa",  // S_G_INVITE
    "Puoi invitare",  // S_G_READY
    "%s: entro %u:00",  // S_G_WAIT_FMT
    "Aspetto %s",  // S_G_LATE_FMT
    "%s \212 in visita",  // S_G_STAYING_FMT
    "%s: pi\227 tardi",  // S_G_DECLINED_FMT
    "Di nuovo tra %u h",  // S_G_AGAIN_FMT
    "%s in viaggio",  // S_G_TRAVEL_FMT
    "%s: ancora %u h",  // S_G_AT_FMT
    "%s \212 da %s",  // S_G_AWAY_FMT
    "Un giorno intero",  // S_G_STAY
    "Un pigiama party",  // S_G_NIGHT
    "Al lavoro",  // S_G_WORK
    "A casa alle %u:00",  // S_G_TODAY_FMT
    "Domani a casa, %u:00",  // S_G_TOMORROW_FMT
    "Dopodomani alle %u:00",  // S_G_LATER_FMT
    "Dalle %u:00",  // S_G_FROM_FMT
    "Invitare %s?",  // S_G_ASK_FMT
    "%s invita il tuo Pok\202mon!",  // S_G_INVITED_FMT
    "Scegli",  // S_G_PICK
    "Pi\227 tardi",  // S_G_NEXT_TIME
    "Mandare %s da %s?",  // S_G_GO_FMT
    "Scegli il nuovo compagno",  // S_G_NEW_COMP
    "Serve un amico in fattoria",  // S_G_NEED_COMP
    "Da %s arriva %s in visita!",  // S_GS_WELCOME
    "Ciao!",  // S_GS_BYE
    "Aspetto un amico per giocare",  // S_GS_WAIT
    "Sono a casa!",  // S_GS_BACK
    "Abbiamo fatto %u gol!",  // S_GS_GOALS
    "Lettini e una lucina accesa!",  // S_GS_BEDS
    "Abbiamo posato %u mattoni!",  // S_GS_BRICKS
    "GO PLUS",  // S_HUB_PGO
    "Cattura e gira da solo",  // S_HUB_PGO_HINT
    "ON",  // S_PGO_ON
    "OFF",  // S_PGO_OFF
    "Spento",  // S_PGO_ST_OFF
    "Niente scheda SD",  // S_PGO_ST_NO_SD
    "Manca secrets.csv",  // S_PGO_ST_NO_SECRETS
    "Errore Bluetooth",  // S_PGO_ST_FAILED
    "In pausa (amici)",  // S_PGO_ST_PAUSED
    "Aspetto il telefono",  // S_PGO_ST_WAITING
    "Abbinamento...",  // S_PGO_ST_HANDSHAKE
    "Connesso",  // S_PGO_ST_CONNECTED
    "Presi %u Girati %u Fuggiti %u",  // S_PGO_TODAY_FMT
    "Punti %u/%u  Oggetti %u/%u",  // S_PGO_PTS_FMT
    "Si spegne tra %u:%02u",  // S_PGO_IDLE_FMT
    "Consuma pi\227 batteria",  // S_PGO_BATTERY
    "GO Plus spento: niente telefono",  // S_PGO_AUTO_OFF
    "GO Plus ha trovato %s!",  // S_PGO_ITEM_FMT
    "Andiamo a catturare!",  // S_SAY_PGO_HI
    "La borsa \212 piena!",  // S_SAY_PGO_BAG
    "Non c'\212 pi\227 posto!",  // S_SAY_PGO_BOX
    "Niente pi\227 ball!",  // S_SAY_PGO_BALLS
    "Presi %u, girati %u!",  // S_SAY_PGO_AWAY_FMT
    "Passi +%u GO+ +%u Altro +%u",  // S_BOOK_IN_PGO_FMT
  },
  // ---------------- PT ----------------
  {
    "Evoluindo!",  // S_EVOLVING
    "Nham nham!",  // S_EATING
    "Ele gosta!",  // S_LIKES
    "Est\240 com fome!",  // S_HUNGRY
    "Precisa de banho!",  // S_NEEDS_BATH
    "Exausto...",  // S_EXHAUSTED
    "Triste...",  // S_SAD
    "Um pouco gordinho...",  // S_CHUBBY
    "\220 SHINY!!",  // S_IS_SHINY
    "Est\240 feliz",  // S_HAPPY
    "VALEU! At\202 mais na fazenda",  // S_FAREWELL
    "Fugiu...",  // S_RUNAWAY
    "Tchau! Acena",  // S_GOODBYE
    "OVO",  // S_EGG_HDR
    "Ovo lend\240rio!?",  // S_EGG_LEGEND
    "Ovo raro!",  // S_EGG_RARE
    "Toque no ovo...",  // S_EGG_TOUCH
    "Mexe-se!",  // S_EGG_MOVES
    "Quase l\240!",  // S_EGG_ALMOST
    "POK\220DEX %u/1025",  // S_POKEDEX_FMT
    "%s%s Niv.%u",  // S_NAME_FMT
    "Soltar %s?",  // S_RELEASE_FMT
    "SIM",  // S_YES
    "NAO",  // S_NO
    "AJUSTES",  // S_SET_TIME
    "p/ cima: voltar",  // S_CLOCK_CANCEL
    "Idioma",  // S_LANG_LABEL
    "MEDALHA!",  // S_MEDAL_BANNER
    "OTIMO!",  // S_GREAT
    "%u DIAS SEGUIDOS!",  // S_STREAK_DAYS_FMT
    "SEQ %u  rec %u",  // S_STREAK_FMT
    "LA\200O",  // S_VIN
    "IDADE %lu dias",  // S_INFO_FMT
    "toque no nome: renomear",  // S_RENAME_HINT
    "HABILIDADE",  // S_BATTLE
    "FOR",  // S_STAT_ATK
    "RES",  // S_STAT_DEF
    "VEL",  // S_STAT_SPE
    "PES",  // S_STAT_WGT
    "MEDALHAS %d/%d",  // S_MEDALS_FMT
    "toque: voltar",  // S_BACK
    "NOME:",  // S_NAME
    "toque: sair",  // S_DETAIL_BACK
    "COM",  // S_BAR_FOOD
    "ALE",  // S_BAR_JOY
    "ENE",  // S_BAR_ENE
    "HIG",  // S_BAR_HYG
    "PROGRESSO",  // S_PROGRESS
    "Niv.%u",  // S_LVL_FMT
    "%u min para Niv.%u",  // S_NEXT_LVL_FMT
    "EVOLUCAO",  // S_EVO_LABEL
    "Forma final",  // S_FINAL_FORM
    "Pronto a evoluir!",  // S_EVO_READY
    "Tudo a 40 para evoluir",  // S_EVO_BLOCKED
    "Evolui em %ud %uh",  // S_EVO_IN_FMT
    "Descuidos: %u",  // S_MISTAKES_FMT
    "SOM ON",  // S_SND_ON
    "SOM OFF",  // S_SND_OFF
    "EVOLUIR",  // S_EVO_TAP
    "%s quer ir \205 fazenda",  // S_FAREWELL_BTN
    "%s sente-se abandonado...",  // S_RUNAWAY_BTN
    "Evoluir?",  // S_EVO_Q
    "Manter forma",  // S_EVO_KEEP
    "Ir morar na fazenda?",  // S_FAR_Q
    "Ir \205 fazenda",  // S_FAR_GO
    "Ficar juntos",  // S_FAR_STAY
    "Escolhe o inicial",  // S_CHOOSE_STARTER
    "Sem sprites",  // S_NO_SPRITES
    "Carrega-os no SD",  // S_LOAD_SPRITES
    "Est\240 doente...",  // S_SICK
    "Guardar",  // S_COLLECT
    "Soltar",  // S_RELEASE
    "FAZENDA %u",  // S_FARM_FMT
    "Fazenda vazia",  // S_FARM_EMPTY
    "Trocar",  // S_SWAP
    "Choque o ovo primeiro",  // S_HATCH_FIRST
    "Para a fazenda!",  // S_TO_FARM
    "Precisa de cartao SD",  // S_NEED_SD
    "KANTO",  // S_REGION_1
    "JOHTO",  // S_REGION_2
    "HOENN",  // S_REGION_3
    "SINNOH",  // S_REGION_4
    "UNOVA",  // S_REGION_5
    "KALOS",  // S_REGION_6
    "ALOLA",  // S_REGION_7
    "GALAR",  // S_REGION_8
    "PALDEA",  // S_REGION_9
    "LOJA  %ld",  // S_SHOP_FMT
    "BOLSA",  // S_BAG
    "DOCE",  // S_ITEM_CANDY
    "REM\220DIO",  // S_ITEM_MEDICINE
    "PO\200AO FOR",  // S_ITEM_POTION_STR
    "PO\200AO VEL",  // S_ITEM_POTION_SPD
    "AMULETO",  // S_ITEM_SHINY_CHARM
    "OVO",  // S_ITEM_EGG_COMMON
    "OVO RARO",  // S_ITEM_EGG_RARE
    "OVO LENDARIO",  // S_ITEM_EGG_LEGEND
    "Comprado!",  // S_BOUGHT
    "Faltam pontos",  // S_NO_POINTS
    "Acabou - v\240 \205 loja",  // S_NONE_LEFT
    "Pronto!",  // S_USED
    "J\240 est\240 no m\240ximo",  // S_MAXED
    "Saud\240vel!",  // S_NOT_SICK
    "Vale no pr\242ximo ovo",  // S_CHARM_AUTO
    "S\242 sem parceiro",  // S_EGG_NEED_EMPTY
    "Sem parceiro",  // S_NO_PARTNER
    "Escolha um ovo",  // S_PICK_EGG
    "LOJA",  // S_GO_SHOP
    "%u jogos %u vit\242rias",  // S_REPORT_FMT
    "+%ld pontos",  // S_REPORT_PTS_FMT
    "Novo recorde!",  // S_REPORT_BEST
    "WI-FI",  // S_WIFI_SETUP
    "Celular: rede TamaPoke",  // S_WIFI_HINT1
    "abra 192.168.4.1",  // S_WIFI_HINT2
    "Wi-Fi salvo",  // S_WIFI_SAVED
    "Buscando partidas...",  // S_SYNCING
    "Erro ao buscar",  // S_SYNC_FAIL
    "Feliz Ano Novo!",  // S_HOL_NEWYEAR
    "Feliz Ano Novo Lunar!",  // S_HOL_CNY
    "Festa das Lanternas!",  // S_HOL_LANTERN
    "Feliz Dia do Amor!",  // S_HOL_VALENTINE
    "Feliz P\240scoa!",  // S_HOL_EASTER
    "Feliz Dia das Maes!",  // S_HOL_MOTHER
    "Festa do Barco-Dragao!",  // S_HOL_DRAGONBOAT
    "Feliz Dia dos Pais!",  // S_HOL_FATHER
    "Feliz Dia do Canad\240!",  // S_HOL_CANADA
    "Festival da Lua!",  // S_HOL_MIDAUTUMN
    "Feliz A\207ao de Gra\207as!",  // S_HOL_THANKSGIVING
    "Feliz Halloween!",  // S_HOL_HALLOWEEN
    "Feliz Natal!",  // S_HOL_CHRISTMAS
    "Parab\202ns, %s!",  // S_HOL_BIRTHDAY
    "DEX %s COMPLETA",  // S_REGION_DONE_FMT
    "+%d pts  Ovo shiny!",  // S_REGION_REWARD_FMT
    "LENDARIO SHINY",  // S_ITEM_EGG_REGION
    "Adora a chuva!",  // S_WX_LIKE_RAIN
    "Odeia a chuva...",  // S_WX_HATE_RAIN
    "Neve! Oba!",  // S_WX_LIKE_SNOW
    "Brr... que frio",  // S_WX_COLD
    "Que sol gostoso!",  // S_WX_LIKE_SUN
    "PASSOS HOJE %lu",  // S_STEPS_FMT
    "ALBUM",  // S_ALBUM
    "ALBUM %d",  // S_ALBUM_FMT
    "Sem lembran\207as",  // S_ALBUM_EMPTY
    "Foi morar na fazenda",  // S_END_FAREWELL
    "Fugiu",  // S_END_RUNAWAY
    "Foi solto",  // S_END_RELEASE
    "Foi \205 fazenda",  // S_END_FARM
    "Tranquilo",  // S_NAT_EASY
    "Guloso",  // S_NAT_GLUTTON
    "Brincalhao",  // S_NAT_PLAYFUL
    "Limpo",  // S_NAT_TIDY
    "Molenga",  // S_NAT_LAZY
    "Bom dia!",  // S_SAY_MORNING
    "Que soninho...",  // S_SAY_NIGHT
    "Quero uma fruta...",  // S_SAY_HUNGRY
    "Banho agora?",  // S_SAY_DIRTY
    "Brinca comigo!",  // S_SAY_BORED
    "Que cansa\207o...",  // S_SAY_TIRED
    "Voc\210 ganhou %u jogos!",  // S_SAY_CHESS_WIN_FMT
    "Bons jogos ontem!",  // S_SAY_CHESS_PLAYED
    "Te amo, %s!",  // S_SAY_LOVE
    "Oi!",  // S_SAY_HI
    "Minha barriga ronca",  // S_SAY_GLUTTON
    "Vamos brincar!",  // S_SAY_PLAYFUL
    "Gosto de ficar limpo",  // S_SAY_TIDY
    "S\242 mais 5 minutinhos",  // S_SAY_LAZY
    "Que dia bonito",  // S_SAY_EASY
    "La\207o",  // S_ACC_BOW
    "Flor",  // S_ACC_FLOWER
    "Bon\202",  // S_ACC_CAP
    "Chap\202u bruxa",  // S_ACC_WITCH
    "Cartola",  // S_ACC_TOPHAT
    "Coroa",  // S_ACC_CROWN
    "ACESSORIOS",  // S_ACCESSORIES
    "JA TEM",  // S_OWNED
    "USANDO",  // S_WEARING
    "Colocou!",  // S_PUT_ON
    "Tirou",  // S_TAKE_OFF
    "%s veio visitar!",  // S_VISIT_FMT
    "Sem backup ainda",  // S_NO_BACKUP
    "Restaurar este backup?",  // S_RESTORE_Q
    "Restaurando...",  // S_RESTORING
    "Que bom~",  // S_SAY_STROKE
    "COLHEITA!",  // S_HARVEST
    "+%u pts",  // S_HARVEST_PTS_FMT
    "Hehe~",  // S_SAY_HEAD
    "Hihihi!",  // S_SAY_BELLY
    "Haha, que c\242cegas!",  // S_SAY_TICKLE
    "Ei, para!",  // S_SAY_ANNOYED
    "Uhuuu!",  // S_SAY_SPIN
    "Del\241cia!",  // S_SAY_YUM
    "Que legal!",  // S_SAY_FUN
    "*espregui\207a*",  // S_SAY_STRETCH
    "Tomei meu rem\202dio!",  // S_SAY_SELFMED
    "PO\200AO EVO",  // S_ITEM_POTION_EVO
    "Nao precisa agora",  // S_CANT_USE
    "BLOQUEADA",  // S_REGION_LOCKED
    "Registre todos os Pok\202mon de ovo de",  // S_UNLOCK_HINT
    "NOVA REGIAO!",  // S_REGION_UNLOCK
    "energia cai %u%% mais lento",  // S_FX_STA_FMT
    "alegria cai %u%% mais lento",  // S_FX_VIT_FMT
    "adoece %u%% menos",  // S_FX_RES_FMT
    "%u/%u",  // S_DATE_FMT
    "DOM",  // S_WD_0
    "SEG",  // S_WD_1
    "TER",  // S_WD_2
    "QUA",  // S_WD_3
    "QUI",  // S_WD_4
    "SEX",  // S_WD_5
    "SAB",  // S_WD_6
    "NUMEROS",  // S_STATS
    "Criados",  // S_ST_RAISED
    "Pok\202dex",  // S_ST_DEX
    "Shiny",  // S_ST_SHINY
    "Regioes abertas",  // S_ST_UNLOCKED
    "Regioes feitas",  // S_ST_DONE
    "Melhor seq.",  // S_ST_STREAK
    "Medalhas",  // S_ST_MEDALS
    "Passos",  // S_ST_STEPS
    "Pontos xadrez",  // S_ST_CHESS
    "Fazenda",  // S_ST_FARM
    "toque: abrir",  // S_TAP_OPEN
    "ATUALIZAR",  // S_SYNC_NOW
    "Sem jogos novos",  // S_SYNC_NONE
    "e seu nome no chess.com",  // S_WIFI_HINT3
    "Ponha o nome chess.com no WI-FI",  // S_NEED_CHESS
    "10.000 passos! +10 pts",  // S_SAY_STEP_BONUS
    "ATIVIDADES",  // S_HUB_TITLE
    "TORNEIO",  // S_HUB_SPORTS
    "Ganhe uma Megapedra",  // S_HUB_SPORTS_HINT
    "Dormindo...",  // S_ASLEEP
    "p/ direita: voltar",  // S_SWIPE_R_BACK
    "MEGAPEDRA",  // S_ITEM_MEGA_STONE
    "MEGA %s%s",  // S_MEGA_NAME_FMT
    "Sem forma Mega",  // S_MEGA_NO_FORM
    "J\240 \202 Mega",  // S_MEGA_ALREADY
    "MEGAEVOLUIU!",  // S_SAY_MEGA
    "Voltou ao normal",  // S_SAY_MEGA_END
    "100m RASOS",  // S_EV_SPRINT
    "BARREIRAS",  // S_EV_HURDLES
    "50m NADO",  // S_EV_SWIM
    "SALTO LONGO",  // S_EV_LONGJUMP
    "SALTO ALTURA",  // S_EV_HIGHJUMP
    "Pura velocidade",  // S_HOW_SPRINT
    "Velocidade e pulo",  // S_HOW_HURDLES
    "Velocidade e f\223lego",  // S_HOW_SWIM
    "For\207a e velocidade",  // S_HOW_LONGJUMP
    "Pura for\207a",  // S_HOW_HIGHJUMP
    "toque: jogar",  // S_TAP_START
    "VAI!",  // S_GO
    "OURO!",  // S_GOLD
    "PRATA",  // S_SILVER
    "BRONZE",  // S_BRONZE
    "Ganhou uma Megapedra!",  // S_GOT_STONE
    "J\240 ganhou a pedra hoje",  // S_STONE_TODAY
    "%u,%u s",  // S_SECS_FMT
    "%u,%02u m",  // S_METERS_FMT
    "vs %s e %s",  // S_VS_FMT
    "Est\240 cansado",  // S_TOO_TIRED
    "VOCE",  // S_YOU
    "B\223nus: El\202trico, Lutador",  // S_BONUS_SPRINT
    "B\223nus: Lutador, Inseto",  // S_BONUS_HURDLES
    "B\223nus: Agua, Gelo",  // S_BONUS_SWIM
    "B\223nus: Lutador, Voador",  // S_BONUS_LONGJUMP
    "B\223nus: Voador, Ps\241quico",  // S_BONUS_HIGHJUMP
    "Voc\210 +%u%%",  // S_BONUS_UP_FMT
    "Voc\210 -%u%%",  // S_BONUS_DOWN_FMT
    "Na grama: ",  // S_GRASS_FOUND
    "C\242d. passos celular",  // S_ST_PHONE
    "PESOS",  // S_EV_LIFT
    "ESCALADA",  // S_EV_CLIMB
    "MERGULHO",  // S_EV_DIVE
    "PATINA\200AO",  // S_EV_SKATE
    "TOCHA",  // S_EV_TORCH
    "TRILHA",  // S_EV_TRAIL
    "Pura for\207a",  // S_HOW_LIFT
    "For\207a e velocidade",  // S_HOW_CLIMB
    "Pura t\202cnica",  // S_HOW_DIVE
    "Pura velocidade",  // S_HOW_SKATE
    "Puro f\223lego",  // S_HOW_TORCH
    "Um pouco de tudo",  // S_HOW_TRAIL
    "B\223nus: Lutador, Met\240lico, Pedra",  // S_BONUS_LIFT
    "B\223nus Pedra, Terrestre, Inseto",  // S_BONUS_CLIMB
    "B\223nus: Agua, Ps\241quico, Voador",  // S_BONUS_DIVE
    "B\223nus: Gelo, Fada",  // S_BONUS_SKATE
    "B\223nus: Fogo, Dragao",  // S_BONUS_TORCH
    "B\223nus: Sombrio, Fantasma, Veneno",  // S_BONUS_TRAIL
    "%u kg",  // S_KG_FMT
    "%u,%u pts",  // S_PTS_FMT
    "%u:%02u",  // S_MINSEC_FMT
    "GINASIO",  // S_GYMS
    "GINASIO %s",  // S_GYMS_TITLE_FMT
    "Ins\241gnias %u/8",  // S_BADGES_FMT
    "LIGA",  // S_LEAGUE
    "CAMPEAO",  // S_CHAMPION
    "deslize: regioes",  // S_GYMS_HINT
    "Ganhe as 8 ins\241gnias antes",  // S_LEAGUE_LOCKED
    "J\240 tentou hoje",  // S_GYM_TRIED
    "Ganhe a ins\241gnia anterior",  // S_GYM_NEED_BADGE
    "Tenha 2 na fazenda",  // S_NEED_FARM2
    "Elite dos 4",  // S_ELITE
    "Campeao",  // S_CHAMP_ROLE
    "DESAFIAR",  // S_CHALLENGE
    "REVANCHE",  // S_REMATCH
    "ESCOLHA 2",  // S_PICK_TWO
    "AVAN\200AR",  // S_NEXT
    "EQUIPE",  // S_LINEUP
    "Toque no seu e troque",  // S_LINEUP_HINT
    "COME\200AR",  // S_START
    "%s  Rodada %u/3",  // S_ROUND_FMT
    "Ganhou!",  // S_ROUND_WON
    "Perdeu",  // S_ROUND_LOST
    "toque: continuar",  // S_TAP_NEXT
    "Ganhou %s!",  // S_GOT_BADGE_FMT
    "E mais: %s",  // S_ALSO_GOT_FMT
    "Perdeu. Tente de novo amanha",  // S_GYM_LOST
    "CAMPEAO!",  // S_LEAGUE_WON
    "Fim da Liga. Tente amanha",  // S_LEAGUE_LOST
    "Normal",  // S_TY_NORMAL
    "Fogo",  // S_TY_FIRE
    "Agua",  // S_TY_WATER
    "Planta",  // S_TY_GRASS
    "El\202trico",  // S_TY_ELECTRIC
    "Gelo",  // S_TY_ICE
    "Lutador",  // S_TY_FIGHTING
    "Venenoso",  // S_TY_POISON
    "Terrestre",  // S_TY_GROUND
    "Voador",  // S_TY_FLYING
    "Ps\241quico",  // S_TY_PSYCHIC
    "Inseto",  // S_TY_BUG
    "Pedra",  // S_TY_ROCK
    "Fantasma",  // S_TY_GHOST
    "Dragao",  // S_TY_DRAGON
    "Sombrio",  // S_TY_DARK
    "Met\240lico",  // S_TY_STEEL
    "Fada",  // S_TY_FAIRY
    "%u ins\241gnias",  // S_BADGES_TOTAL_FMT
    "LAZER",  // S_HUB_FUN
    "Pesca, pomar, mina...",  // S_HUB_FUN_HINT
    "LAZER  %ld",  // S_FUN_TITLE_FMT
    "POMAR",  // S_FUN_GARDEN
    "PESCA",  // S_FUN_FISH
    "MINA",  // S_FUN_MINE
    "TESOURO",  // S_FUN_QUEST
    "Planta Inseto Terrestre Veneno Fada",  // S_NEED_GARDEN
    "Precisa: Agua Gelo Dragao",  // S_NEED_FISH
    "Precisa: Pedra Met\240lico Lutador Fogo",  // S_NEED_MINE
    "Normal Voador El\202t Ps\241q Fant Sombrio",  // S_NEED_QUEST
    "Podem ir: %u",  // S_FUN_WHO_FMT
    "%u pts",  // S_PTS_COST_FMT
    "Ganhou no xadrez: sorte dupla!",  // S_LUCK_WON
    "Jogou xadrez: +1 pr\210mio",  // S_LUCK_PLAYED
    "Jogue xadrez e tenha sorte",  // S_LUCK_NONE
    "QUEM VAI?",  // S_WHO_GOES
    "Ca\207ando tesouros",  // S_AWAY
    "Faltam %u min",  // S_MIN_LEFT_FMT
    "Faltam %u h",  // S_HOURS_LEFT_FMT
    "%u maduras",  // S_RIPE_FMT
    "Voltou! Pegue",  // S_QUEST_BACK
    "PLANTAR",  // S_PLANT
    "REGAR",  // S_WATER
    "COLHEITA",  // S_REAP
    "J\240 regado",  // S_WATERED
    "Madura!",  // S_RIPE
    "Rel\242gio sem hora",  // S_TIME_UNSET
    "LAN\200AR",  // S_CAST
    "Espere o peixe...",  // S_WAIT_BITE
    "J\240! Toque!",  // S_BITE
    "Que peixao!",  // S_GREAT_CATCH
    "S\242 um peixinho",  // S_SMALL_CATCH
    "CAVAR",  // S_DIG
    "Toque na pedra!",  // S_TAP_ROCK
    "PARTIR",  // S_GO_OUT
    "Volta em 1 hora",  // S_BACK_IN_HOUR
    "PEGAR",  // S_CLAIM
    "Algu\202m j\240 saiu",  // S_QUEST_BUSY
    "Ganhou",  // S_LOOT
    "FRUTA FOR",  // S_ITEM_FRUIT_STA
    "FRUTA RES",  // S_ITEM_FRUIT_RES
    "FRUTA VEL",  // S_ITEM_FRUIT_VIT
    "FRUTA OURO",  // S_ITEM_FRUIT_GOLD
    "PEIXE",  // S_ITEM_FISH
    "P\220ROLA",  // S_ITEM_PEARL
    "MEGAFRAGMENTO",  // S_ITEM_SHARD
    "OVO DE AGUA",  // S_ITEM_EGG_WATER
    "OVO FOSSIL",  // S_ITEM_EGG_FOSSIL
    "Cheio hoje: s\242 um lanche",  // S_FRUIT_FULL
    "10 fragmentos = 1 Megapedra",  // S_SHARD_AUTO
    "FOR +3",  // S_FRUIT_STA_UP
    "RES +3",  // S_FRUIT_RES_UP
    "VEL +3",  // S_FRUIT_VIT_UP
    "Tudo +3, que alegria!",  // S_FRUIT_GOLD_UP
    "Que alegria!",  // S_PEARL_HAPPY
    "Nham, cheinho!",  // S_FISH_YUM
    "FAZENDA",  // S_HUB_FARM
    "%u Pok\202mon",  // S_FARM_SUB_FMT
    "RESTAURAR",  // S_RESTORE
    "x%u",  // S_OWN_FMT
    "Bom em: %s, %s",  // S_GOOD_AT_FMT
    "PS %u  ATQ %u  DEF %u  VEL %u",  // S_BASE_FMT
    "FOR %u  RES %u  VEL %u",  // S_TRAIN_FMT
    "Tente outra equipe,",  // S_GYM_TIP1
    "ou treine com frutas",  // S_GYM_TIP2
    "Ins\241gnias",  // S_ST_BADGES
    "T\241tulos da Liga",  // S_ST_CHAMP
    "Achados",  // S_ST_FUN
    "%u h",  // S_HOURS_FMT
    "%u min",  // S_MINS_FMT
    "Comprar: %u pts?",  // S_BUY_FOR_FMT
    "Gastar %u pts?",  // S_SPEND_Q_FMT
    "PONTOS  %ld",  // S_BOOK_FMT
    "Esta semana",  // S_THIS_WEEK
    "Xadrez +%u (ganhou %u)",  // S_BOOK_CHESS_FMT
    "Passos +%u  Outros +%u",  // S_BOOK_IN_FMT
    "Loja -%u  Lazer -%u",  // S_BOOK_OUT_FMT
    "Sem. passada: +%u  -%u",  // S_BOOK_LAST_FMT
    "Quase tudo veio do xadrez!",  // S_BOOK_CHESS_TOP
    "Jogue xadrez p/ ganhar mais",  // S_BOOK_MORE_CHESS
    "SEM. PASSADA",  // S_WEEK_BANNER
    "Xadrez +%u, gastou %u",  // S_WEEK_SUM_FMT
    "HOQUEI",  // S_HOCKEY_BANNER
    "%u min hoje, +%u pts",  // S_HOCKEY_FMT
    "%u min hoje (j\240 no m\240ximo)",  // S_HOCKEY_MAX_FMT
    "AMIGOS",  // S_HUB_LINK
    "Junte os aparelhos",  // S_HUB_LINK_HINT
    "Procurando amigos...",  // S_LINK_WAITING
    "Ningu\202m aqui ainda",  // S_LINK_NOBODY
    "Toque: ser amigos",  // S_LINK_TAP
    "Amigo, conectado",  // S_LINK_FRIEND_OK
    "Amigo",  // S_LINK_FRIEND
    "Reconectar",  // S_LINK_REPAIR
    "Est\240 longe",  // S_LINK_FAR
    "Desatualizado",  // S_LINK_UPDATE
    "Treinador de %s",  // S_LINK_ASK_FMT
    "Ser amigos?",  // S_LINK_ASK2
    "quer ser seu amigo",  // S_LINK_ASKED2
    "Esperando o SIM...",  // S_LINK_WAIT_YES
    "Igual nas duas telas?",  // S_LINK_CODE_HINT
    "Agora \202 amigo de %s!",  // S_LINK_DONE_FMT
    "Falhou, tente de novo",  // S_LINK_FAIL
    "Disse nao",  // S_LINK_SAID_NO
    "Reconectar?",  // S_LINK_REPAIR_Q
    "Lista de amigos cheia",  // S_LINK_FULL
    "BRINCAR",  // S_FR_PLAY
    "Pular juntos",  // S_FR_PLAY_SUB
    "MIMO",  // S_FR_GIFT
    "Da sua bolsa",  // S_FR_GIFT_SUB
    "CORRIDA",  // S_FR_RACE
    "Provas do torneio",  // S_FR_RACE_SUB
    "LIDER",  // S_FR_GYM
    "Voc\210 2 + amigo 1",  // S_FR_GYM_SUB
    "FOTOS",  // S_FR_PHOTO
    "%u at\202 agora",  // S_FR_PHOTO_SUB_FMT
    "Amigo precisa atualizar",  // S_FR_OLD
    "Toquem juntos no Pok\202mon!",  // S_FR_HIFIVE_HINT
    "Toca aqui!",  // S_FR_HIFIVE
    "Qual presente?",  // S_FR_GIFT_PICK
    "Sua bolsa est\240 vazia",  // S_FR_GIFT_EMPTY
    "Dar de presente?",  // S_FR_GIFT_Q
    "Esperando o amigo...",  // S_FR_GIFT_WAIT
    "%s te mandou",  // S_FR_GIFT_IN_FMT
    "%s. Aceita?",  // S_FR_GIFT_IN2_FMT
    "Presente entregue!",  // S_FR_GIFT_SENT
    "Recusado: voltou \205 bolsa",  // S_FR_GIFT_BACK
    "Ganhou %s!",  // S_FR_GIFT_GOT_FMT
    "%s quer correr",  // S_FR_RACE_IN_FMT
    "%s quer gin\240sio",  // S_FR_GYM_IN_FMT
    "%s - vamos?",  // S_FR_GO_Q_FMT
    "Esperando seu amigo...",  // S_FR_WAIT_FRIEND
    "Seu amigo est\240 ocupado",  // S_FR_BUSY
    "Pok\202mon do amigo nao pode ir",  // S_FR_CANT
    "Seu amigo saiu",  // S_FR_GONE
    "Escolha 1 da fazenda",  // S_PICK_ONE
    "Venceram juntos!",  // S_FR_WON
    "Nao deu desta vez",  // S_FR_LOST
    "Sem fotos ainda",  // S_FR_NO_PHOTOS
    "Corram!",  // S_FR_RUN
    "Pega!",  // S_FR_CATCH
    "Dancem!",  // S_FR_DANCE
    "JUNTOS",  // S_LINK_TITLE
    "Juntos e cartas",  // S_HUB_FRIENDS_SUB
    "Visita, carta, mimo",  // S_ML_READY
    "Encontrem-se 1 vez",  // S_ML_NEED_MEET
    "Sem amigos ainda",  // S_ML_NO_FRIENDS
    "ATUALIZAR",  // S_ML_SYNC
    "Envio em breve",  // S_ML_SYNCING
    "VISITAR",  // S_ML_VISIT
    "Mande seu parceiro",  // S_ML_VISIT_SUB
    "CARTA",  // S_ML_CARD
    "Um mensageiro leva",  // S_ML_CARD_SUB
    "MIMO",  // S_ML_GIFT
    "%u a caminho",  // S_ML_ONWAY_FMT
    "Qual mensageiro?",  // S_ML_PICK_MSGR
    "O que dizer?",  // S_ML_PICK_PHRASE
    "Qual figurinha?",  // S_ML_PICK_STICKER
    "%s vai levar",  // S_ML_CARRIES_FMT
    "Enviar?",  // S_ML_SEND_Q
    "Visitar %s?",  // S_ML_VISIT_Q_FMT
    "Enviado! Chega na pr\242xima conexao",  // S_ML_SENT
    "Muitas cartas, espere um pouco",  // S_ML_FULL
    "Chega de visitas hoje",  // S_ML_LIMIT
    "De %s:",  // S_ML_FROM_CARD_FMT
    "%s te mandou:",  // S_ML_FROM_GIFT_FMT
    "De %s, %s veio te ver!",  // S_ML_VISITED_FMT
    "Um presente voltou \205 bolsa",  // S_ML_BACK
    "Toque p/ abrir",  // S_ML_TAP
    "Ol\240!",  // S_PH_HELLO
    "Saudades!",  // S_PH_MISS
    "Vamos brincar!",  // S_PH_PLAY
    "At\202 amanha!",  // S_PH_TOMORROW
    "Bom dia!",  // S_PH_MORNING
    "Bons sonhos!",  // S_PH_DREAMS
    "Obrigado!",  // S_PH_THANKS
    "Voc\210 consegue!",  // S_PH_CHEER
    "Feliz anivers\240rio!",  // S_PH_BIRTHDAY
    "Tive um dia \242timo!",  // S_PH_HAPPY
    "Ganhei no xadrez hoje!",  // S_PH_CHESS
    "Meu Pok\202mon evoluiu!",  // S_PH_EVOLVED
    "BACKUP",  // S_BACKUP
    "SALVAR JA",  // S_BK_SAVE
    "Salvar novo backup?",  // S_BK_SAVE_Q
    "Backup salvo",  // S_BK_SAVED
    "Backup falhou",  // S_BK_FAIL
    "PREMIO",  // S_REWARD_BANNER
    "+%u pts (%u hoje)",  // S_REWARD_FMT
    "H\242quei +%u  Pr\210mio +%u",  // S_BOOK_EXTRA_FMT
    "Nao evolui dormindo",  // S_EVO_ASLEEP
    "A pr\242xima forma est\240 na fazenda",  // S_EVO_FARM
    "Cidade salva",  // S_PLACE_OK
    "Cidade nao achada",  // S_PLACE_BAD
    "PO\200AO RES",  // S_ITEM_POTION_END
    "ALTO",  // S_VOL_HIGH
    "M\220DIO",  // S_VOL_MED
    "BAIXO",  // S_VOL_LOW
    "%uh %umin para Niv.%u",  // S_NEXT_LVL_H_FMT
    "Ajuste o WI-FI antes",  // S_ML_NO_WIFI
    "Registre 10 Pok\202mon de",  // S_UNLOCK_EASY_HINT
    "MENTA",  // S_ITEM_MINT
    "J\240 tem um na fazenda",  // S_FARM_HAS_ONE
    "TROCAR",  // S_FR_TRADE
    "Pok\202mon da fazenda",  // S_FR_TRADE_SUB
    "%s quer trocar:",  // S_FR_TRADE_IN_FMT
    "Trocar!",  // S_FR_TRADE_GO
    "Voc\210 ganhou %s!",  // S_FR_TRADE_GOT_FMT
    "Sem troca desta vez",  // S_FR_TRADE_NO
    "%s j\240 tem esse",  // S_FR_TRADE_HAS_FMT
    "Escolha outro",  // S_FR_TRADE_SAME
    "DOCE BRILHANTE",  // S_ITEM_SHINY_CANDY
    "%s agora \202 brilhante!",  // S_SHINY_NOW_FMT
    "Sem cores brilhantes",  // S_NO_SHINY_ART
    "Convidar",  // S_G_INVITE
    "Pode convidar",  // S_G_READY
    "%s: at\202 %u:00",  // S_G_WAIT_FMT
    "Espero %s",  // S_G_LATE_FMT
    "%s de visita",  // S_G_STAYING_FMT
    "%s vem outro dia",  // S_G_DECLINED_FMT
    "De novo em %u h",  // S_G_AGAIN_FMT
    "%s a caminho",  // S_G_TRAVEL_FMT
    "%s: faltam %u h",  // S_G_AT_FMT
    "%s est\240 com %s",  // S_G_AWAY_FMT
    "Um dia inteiro",  // S_G_STAY
    "Uma noite fora",  // S_G_NIGHT
    "Dia de trabalho",  // S_G_WORK
    "Volta hoje \205s %u:00",  // S_G_TODAY_FMT
    "Volta amanha %u:00",  // S_G_TOMORROW_FMT
    "Volta em dois dias \205s %u:00",  // S_G_LATER_FMT
    "A partir das %u:00",  // S_G_FROM_FMT
    "Convidar %s?",  // S_G_ASK_FMT
    "%s convida seu Pok\202mon!",  // S_G_INVITED_FMT
    "Escolher",  // S_G_PICK
    "Outro dia",  // S_G_NEXT_TIME
    "Mandar %s para %s?",  // S_G_GO_FMT
    "Escolha outro parceiro",  // S_G_NEW_COMP
    "Precisa de um na fazenda",  // S_G_NEED_COMP
    "De %s chegou %s para ficar!",  // S_GS_WELCOME
    "Tchau!",  // S_GS_BYE
    "Espero um amigo para brincar",  // S_GS_WAIT
    "Voltei!",  // S_GS_BACK
    "Fizemos %u gols!",  // S_GS_GOALS
    "Dormimos em caminhas com luz.",  // S_GS_BEDS
    "Colocamos %u tijolos!",  // S_GS_BRICKS
    "GO PLUS",  // S_HUB_PGO
    "Captura e gira sozinho",  // S_HUB_PGO_HINT
    "ON",  // S_PGO_ON
    "OFF",  // S_PGO_OFF
    "Desligado",  // S_PGO_ST_OFF
    "Sem SD",  // S_PGO_ST_NO_SD
    "Falta secrets.csv",  // S_PGO_ST_NO_SECRETS
    "Falha no Bluetooth",  // S_PGO_ST_FAILED
    "Pausa (amigos)",  // S_PGO_ST_PAUSED
    "Esperando o celular",  // S_PGO_ST_WAITING
    "Pareando...",  // S_PGO_ST_HANDSHAKE
    "Conectado",  // S_PGO_ST_CONNECTED
    "Pegos %u Girados %u Fugas %u",  // S_PGO_TODAY_FMT
    "Pontos %u/%u  Itens %u/%u",  // S_PGO_PTS_FMT
    "Desliga em %u:%02u",  // S_PGO_IDLE_FMT
    "Gasta mais bateria",  // S_PGO_BATTERY
    "GO Plus desligado: sem celular",  // S_PGO_AUTO_OFF
    "GO Plus achou %s!",  // S_PGO_ITEM_FMT
    "Vamos capturar!",  // S_SAY_PGO_HI
    "A bolsa est\240 cheia!",  // S_SAY_PGO_BAG
    "Sem espa\207o!",  // S_SAY_PGO_BOX
    "Sem bolas!",  // S_SAY_PGO_BALLS
    "Pegou %u, girou %u!",  // S_SAY_PGO_AWAY_FMT
    "Passos +%u GO+ +%u Outros +%u",  // S_BOOK_IN_PGO_FMT
  },
  // ---------------- JA ----------------
  {
    "しんかした！",  // S_EVOLVING
    "おいしい！",  // S_EATING
    "うれしそう！",  // S_LIKES
    "おなかすいた！",  // S_HUNGRY
    "おふろにいれて！",  // S_NEEDS_BATH
    "つかれた...",  // S_EXHAUSTED
    "かなしい...",  // S_SAD
    "ちょっとふとった...",  // S_CHUBBY
    "いろちがい！！",  // S_IS_SHINY
    "ごきげん！",  // S_HAPPY
    "ありがとう！まきばでまたね",  // S_FAREWELL
    "にげちゃった...",  // S_RUNAWAY
    "バイバイ！",  // S_GOODBYE
    "たまご",  // S_EGG_HDR
    "でんせつのたまご！？",  // S_EGG_LEGEND
    "めずらしいたまご！",  // S_EGG_RARE
    "たまごをタッチ...",  // S_EGG_TOUCH
    "うごいた！",  // S_EGG_MOVES
    "もうすぐ！",  // S_EGG_ALMOST
    "ずかん %u/1025",  // S_POKEDEX_FMT
    "%s%s Lv.%u",  // S_NAME_FMT
    "%s とおわかれ？",  // S_RELEASE_FMT
    "はい",  // S_YES
    "いいえ",  // S_NO
    "せってい",  // S_SET_TIME
    "うえへ: もどる",  // S_CLOCK_CANCEL
    "ことば",  // S_LANG_LABEL
    "メダル！",  // S_MEDAL_BANNER
    "すごい！",  // S_GREAT
    "%u にちれんぞく！",  // S_STREAK_DAYS_FMT
    "れんぞく %u  きろく %u",  // S_STREAK_FMT
    "なかよし",  // S_VIN
    "うまれて%luにち",  // S_INFO_FMT
    "なまえをタッチ: へんこう",  // S_RENAME_HINT
    "のうりょく",  // S_BATTLE
    "ちから",  // S_STAT_ATK
    "ねばり",  // S_STAT_DEF
    "すばやさ",  // S_STAT_SPE
    "たいじゅう",  // S_STAT_WGT
    "メダル %d/%d",  // S_MEDALS_FMT
    "タッチ: もどる",  // S_BACK
    "なまえ:",  // S_NAME
    "おす: もどる",  // S_DETAIL_BACK
    "ごはん",  // S_BAR_FOOD
    "ごきげん",  // S_BAR_JOY
    "げんき",  // S_BAR_ENE
    "きれい",  // S_BAR_HYG
    "せいちょう",  // S_PROGRESS
    "Lv.%u",  // S_LVL_FMT
    "あと%uふんで Lv.%u",  // S_NEXT_LVL_FMT
    "しんか",  // S_EVO_LABEL
    "さいしゅうけい",  // S_FINAL_FORM
    "しんかできる！",  // S_EVO_READY
    "ぜんぶ40でしんか",  // S_EVO_BLOCKED
    "しんか: %uにち%uじかん",  // S_EVO_IN_FMT
    "おせわミス: %u",  // S_MISTAKES_FMT
    "おと",  // S_SND_ON
    "おと",  // S_SND_OFF
    "しんか",  // S_EVO_TAP
    "%sが まきばへいきたい",  // S_FAREWELL_BTN
    "%sがさびしがっている...",  // S_RUNAWAY_BTN
    "しんかする？",  // S_EVO_Q
    "このまま",  // S_EVO_KEEP
    "まきばへ いく？",  // S_FAR_Q
    "まきばへ",  // S_FAR_GO
    "いっしょにいる",  // S_FAR_STAY
    "さいしょのポケモンをえらぶ",  // S_CHOOSE_STARTER
    "スプライトなし",  // S_NO_SPRITES
    "SDにいれてください",  // S_LOAD_SPRITES
    "ぐあいがわるい...",  // S_SICK
    "あずける",  // S_COLLECT
    "おわかれ",  // S_RELEASE
    "まきば %u",  // S_FARM_FMT
    "まきばはからっぽ",  // S_FARM_EMPTY
    "いれかえ",  // S_SWAP
    "まず たまごを かえそう",  // S_HATCH_FIRST
    "まきばへ いくよ！",  // S_TO_FARM
    "SDカードが ひつよう",  // S_NEED_SD
    "カントー",  // S_REGION_1
    "ジョウト",  // S_REGION_2
    "ホウエン",  // S_REGION_3
    "シンオウ",  // S_REGION_4
    "イッシュ",  // S_REGION_5
    "カロス",  // S_REGION_6
    "アローラ",  // S_REGION_7
    "ガラル",  // S_REGION_8
    "パルデア",  // S_REGION_9
    "おみせ  %ld",  // S_SHOP_FMT
    "バッグ",  // S_BAG
    "アメ",  // S_ITEM_CANDY
    "くすり",  // S_ITEM_MEDICINE
    "ちからアップ",  // S_ITEM_POTION_STR
    "はやさアップ",  // S_ITEM_POTION_SPD
    "おまもり",  // S_ITEM_SHINY_CHARM
    "たまご",  // S_ITEM_EGG_COMMON
    "レアたまご",  // S_ITEM_EGG_RARE
    "でんせつ",  // S_ITEM_EGG_LEGEND
    "かった！",  // S_BOUGHT
    "ポイントがたりない",  // S_NO_POINTS
    "もうない おみせへ",  // S_NONE_LEFT
    "できた！",  // S_USED
    "もう MAXだよ",  // S_MAXED
    "げんきだよ",  // S_NOT_SICK
    "つぎのたまごにきくよ",  // S_CHARM_AUTO
    "あいぼうがいないときだけ",  // S_EGG_NEED_EMPTY
    "あいぼうなし",  // S_NO_PARTNER
    "たまごをえらぶ",  // S_PICK_EGG
    "おみせ",  // S_GO_SHOP
    "%uゲーム %uかち",  // S_REPORT_FMT
    "+%ld ポイント",  // S_REPORT_PTS_FMT
    "しんきろく！",  // S_REPORT_BEST
    "WI-FI",  // S_WIFI_SETUP
    "スマホ: TamaPokeにつなぐ",  // S_WIFI_HINT1
    "192.168.4.1をひらく",  // S_WIFI_HINT2
    "Wi-Fi ほぞん！",  // S_WIFI_SAVED
    "チェスよみこみ...",  // S_SYNCING
    "つうしんエラー",  // S_SYNC_FAIL
    "しんねんおめでとう",  // S_HOL_NEWYEAR
    "しゅんせつ おめでとう！",  // S_HOL_CNY
    "ランタンまつり！",  // S_HOL_LANTERN
    "ハッピーバレンタイン！",  // S_HOL_VALENTINE
    "イースターだよ！",  // S_HOL_EASTER
    "きょうは ははのひ！",  // S_HOL_MOTHER
    "たんごのせっく！",  // S_HOL_DRAGONBOAT
    "きょうは ちちのひ！",  // S_HOL_FATHER
    "ハッピーカナダデー！",  // S_HOL_CANADA
    "おつきみだよ！",  // S_HOL_MIDAUTUMN
    "かんしゃさいだよ！",  // S_HOL_THANKSGIVING
    "ハッピーハロウィン！",  // S_HOL_HALLOWEEN
    "メリークリスマス！",  // S_HOL_CHRISTMAS
    "たんじょうびだね %s！",  // S_HOL_BIRTHDAY
    "%sずかんコンプ",  // S_REGION_DONE_FMT
    "+%dpt いろちがいたまご",  // S_REGION_REWARD_FMT
    "ひかるでんせつ",  // S_ITEM_EGG_REGION
    "あめ だいすき！",  // S_WX_LIKE_RAIN
    "あめは きらい...",  // S_WX_HATE_RAIN
    "ゆきだ わーい",  // S_WX_LIKE_SNOW
    "ぶるぶる...さむい",  // S_WX_COLD
    "おひさま ぽかぽか！",  // S_WX_LIKE_SUN
    "きょうのほすう %lu",  // S_STEPS_FMT
    "アルバム",  // S_ALBUM
    "アルバム %d",  // S_ALBUM_FMT
    "おもいでは まだ",  // S_ALBUM_EMPTY
    "まきばで いんたい",  // S_END_FAREWELL
    "にげた",  // S_END_RUNAWAY
    "おわかれ",  // S_END_RELEASE
    "まきばへ",  // S_END_FARM
    "おっとり",  // S_NAT_EASY
    "くいしんぼ",  // S_NAT_GLUTTON
    "あそびずき",  // S_NAT_PLAYFUL
    "きれい",  // S_NAT_TIDY
    "ねぼう",  // S_NAT_LAZY
    "おはよう！",  // S_SAY_MORNING
    "ねむくなってきた...",  // S_SAY_NIGHT
    "きのみ たべたい...",  // S_SAY_HUNGRY
    "おふろかな？",  // S_SAY_DIRTY
    "あそんでよ！",  // S_SAY_BORED
    "くたくた...",  // S_SAY_TIRED
    "%uかいも かったね！",  // S_SAY_CHESS_WIN_FMT
    "きのうのチェス おつかれ！",  // S_SAY_CHESS_PLAYED
    "%s だいすき！",  // S_SAY_LOVE
    "やあ！",  // S_SAY_HI
    "おなかが ぐーぐー",  // S_SAY_GLUTTON
    "あそぼう！",  // S_SAY_PLAYFUL
    "きれいなのが すき",  // S_SAY_TIDY
    "あと5ふんだけ...",  // S_SAY_LAZY
    "きょうも しあわせ",  // S_SAY_EASY
    "リボン",  // S_ACC_BOW
    "おはな",  // S_ACC_FLOWER
    "ぼうし",  // S_ACC_CAP
    "まじょぼうし",  // S_ACC_WITCH
    "ハット",  // S_ACC_TOPHAT
    "おうかん",  // S_ACC_CROWN
    "アクセサリー",  // S_ACCESSORIES
    "もってる",  // S_OWNED
    "つけてる",  // S_WEARING
    "つけた！",  // S_PUT_ON
    "はずした",  // S_TAKE_OFF
    "%sが あそびにきた！",  // S_VISIT_FMT
    "バックアップなし",  // S_NO_BACKUP
    "バックアップから もどす？",  // S_RESTORE_Q
    "もどしてる...",  // S_RESTORING
    "きもちいい～",  // S_SAY_STROKE
    "しゅうかく！",  // S_HARVEST
    "+%u pt",  // S_HARVEST_PTS_FMT
    "えへへ～",  // S_SAY_HEAD
    "きゃっきゃっ！",  // S_SAY_BELLY
    "あはは くすぐったい！",  // S_SAY_TICKLE
    "もう やめてよ！",  // S_SAY_ANNOYED
    "くるくる",  // S_SAY_SPIN
    "おいしい",  // S_SAY_YUM
    "たのしい！",  // S_SAY_FUN
    "*う～んと のび*",  // S_SAY_STRETCH
    "くすりを のんだよ！",  // S_SAY_SELFMED
    "しんかのもと",  // S_ITEM_POTION_EVO
    "いまは いらない",  // S_CANT_USE
    "ロック",  // S_REGION_LOCKED
    "たまごのポケモンを ぜんぶとうろく",  // S_UNLOCK_HINT
    "つぎのちほう！",  // S_REGION_UNLOCK
    "げんきが %u%% へりにくい",  // S_FX_STA_FMT
    "ごきげんが %u%% へりにくい",  // S_FX_VIT_FMT
    "びょうきが %u%% へる",  // S_FX_RES_FMT
    "%u/%u",  // S_DATE_FMT
    "日",  // S_WD_0
    "月",  // S_WD_1
    "火",  // S_WD_2
    "水",  // S_WD_3
    "木",  // S_WD_4
    "金",  // S_WD_5
    "土",  // S_WD_6
    "きろく",  // S_STATS
    "そだてた",  // S_ST_RAISED
    "ずかん",  // S_ST_DEX
    "キラキラ",  // S_ST_SHINY
    "ひらいたちほう",  // S_ST_UNLOCKED
    "そろったちほう",  // S_ST_DONE
    "れんぞくきろく",  // S_ST_STREAK
    "メダル",  // S_ST_MEDALS
    "ほすう",  // S_ST_STEPS
    "チェスポイント",  // S_ST_CHESS
    "まきば",  // S_ST_FARM
    "タッチ: みる",  // S_TAP_OPEN
    "よみこむ",  // S_SYNC_NOW
    "まだ ふえてない",  // S_SYNC_NONE
    "chess.comのなまえも せってい",  // S_WIFI_HINT3
    "WI-FIで chess.comを せってい",  // S_NEED_CHESS
    "10,000ぽ！ +10ポイント",  // S_SAY_STEP_BONUS
    "なにする？",  // S_HUB_TITLE
    "たいかい",  // S_HUB_SPORTS
    "メガストーンをゲット",  // S_HUB_SPORTS_HINT
    "ねてるよ...",  // S_ASLEEP
    "みぎへスワイプ:もどる",  // S_SWIPE_R_BACK
    "メガストーン",  // S_ITEM_MEGA_STONE
    "メガ%s%s",  // S_MEGA_NAME_FMT
    "メガシンカなし",  // S_MEGA_NO_FORM
    "もうメガシンカ",  // S_MEGA_ALREADY
    "メガシンカした！",  // S_SAY_MEGA
    "もとにもどった",  // S_SAY_MEGA_END
    "100mダッシュ",  // S_EV_SPRINT
    "ハードル",  // S_EV_HURDLES
    "50mすいえい",  // S_EV_SWIM
    "はばとび",  // S_EV_LONGJUMP
    "たかとび",  // S_EV_HIGHJUMP
    "はやさが だいじ",  // S_HOW_SPRINT
    "すばやさと ジャンプ",  // S_HOW_HURDLES
    "すばやさと スタミナ",  // S_HOW_SWIM
    "ちからと すばやさ",  // S_HOW_LONGJUMP
    "ちからが だいじ",  // S_HOW_HIGHJUMP
    "おす:はじめる",  // S_TAP_START
    "ドン！",  // S_GO
    "きん！",  // S_GOLD
    "ぎん",  // S_SILVER
    "どう",  // S_BRONZE
    "メガストーン ゲット！",  // S_GOT_STONE
    "きょうは もうゲットした",  // S_STONE_TODAY
    "%u.%u秒",  // S_SECS_FMT
    "%u.%02u m",  // S_METERS_FMT
    "vs %sと%s",  // S_VS_FMT
    "つかれすぎ",  // S_TOO_TIRED
    "きみ",  // S_YOU
    "ボーナス: でんき・かくとう",  // S_BONUS_SPRINT
    "ボーナス: かくとう・むし",  // S_BONUS_HURDLES
    "ボーナス:みず・こおり",  // S_BONUS_SWIM
    "ボーナス: かくとう・ひこう",  // S_BONUS_LONGJUMP
    "ボーナス: ひこう・エスパー",  // S_BONUS_HIGHJUMP
    "きみ +%u%%",  // S_BONUS_UP_FMT
    "きみ -%u%%",  // S_BONUS_DOWN_FMT
    "くさむらに: ",  // S_GRASS_FOUND
    "スマホほすうコード",  // S_ST_PHONE
    "おもりあげ",  // S_EV_LIFT
    "いわのぼり",  // S_EV_CLIMB
    "とびこみ",  // S_EV_DIVE
    "スケート",  // S_EV_SKATE
    "せいかリレー",  // S_EV_TORCH
    "トレイルラン",  // S_EV_TRAIL
    "ちからが だいじ",  // S_HOW_LIFT
    "ちからと すばやさ",  // S_HOW_CLIMB
    "テクニックが だいじ",  // S_HOW_DIVE
    "はやさが だいじ",  // S_HOW_SKATE
    "スタミナが だいじ",  // S_HOW_TORCH
    "ぜんぶ すこしずつ",  // S_HOW_TRAIL
    "ボーナス: かくとう・はがね・いわ",  // S_BONUS_LIFT
    "ボーナス: いわ・じめん・むし",  // S_BONUS_CLIMB
    "ボーナス: みず・エスパー・ひこう",  // S_BONUS_DIVE
    "+こおり・フェアリー",  // S_BONUS_SKATE
    "+ほのお・ドラゴン",  // S_BONUS_TORCH
    "ボーナス: あく・ゴースト・どく",  // S_BONUS_TRAIL
    "%u kg",  // S_KG_FMT
    "%u.%u てん",  // S_PTS_FMT
    "%u:%02u",  // S_MINSEC_FMT
    "ジム",  // S_GYMS
    "%sジム",  // S_GYMS_TITLE_FMT
    "バッジ %u/8",  // S_BADGES_FMT
    "リーグ",  // S_LEAGUE
    "チャンプ",  // S_CHAMPION
    "スワイプ: ちほう",  // S_GYMS_HINT
    "バッジを 8こ あつめてね",  // S_LEAGUE_LOCKED
    "きょうは ちょうせんずみ",  // S_GYM_TRIED
    "まえの バッジが ひつよう",  // S_GYM_NEED_BADGE
    "まきばに2ひき ひつよう",  // S_NEED_FARM2
    "してんのう",  // S_ELITE
    "チャンプ",  // S_CHAMP_ROLE
    "ちょうせん",  // S_CHALLENGE
    "もういちど",  // S_REMATCH
    "えらぶ: 2",  // S_PICK_TWO
    "つぎへ",  // S_NEXT
    "チーム",  // S_LINEUP
    "タッチで いれかえ",  // S_LINEUP_HINT
    "スタート",  // S_START
    "%s  ラウンド%u/3",  // S_ROUND_FMT
    "かった！",  // S_ROUND_WON
    "まけた",  // S_ROUND_LOST
    "タッチ: つぎへ",  // S_TAP_NEXT
    "%sを ゲット！",  // S_GOT_BADGE_FMT
    "おまけ: %s",  // S_ALSO_GOT_FMT
    "まけちゃった... またあした！",  // S_GYM_LOST
    "チャンピオン",  // S_LEAGUE_WON
    "リーグは おわり。またあした！",  // S_LEAGUE_LOST
    "ノーマル",  // S_TY_NORMAL
    "ほのお",  // S_TY_FIRE
    "みず",  // S_TY_WATER
    "くさ",  // S_TY_GRASS
    "でんき",  // S_TY_ELECTRIC
    "こおり",  // S_TY_ICE
    "かくとう",  // S_TY_FIGHTING
    "どく",  // S_TY_POISON
    "じめん",  // S_TY_GROUND
    "ひこう",  // S_TY_FLYING
    "エスパー",  // S_TY_PSYCHIC
    "むし",  // S_TY_BUG
    "いわ",  // S_TY_ROCK
    "ゴースト",  // S_TY_GHOST
    "ドラゴン",  // S_TY_DRAGON
    "あく",  // S_TY_DARK
    "はがね",  // S_TY_STEEL
    "フェアリ",  // S_TY_FAIRY
    "バッジ %uこ",  // S_BADGES_TOTAL_FMT
    "あそび",  // S_HUB_FUN
    "つり・はたけ・ほる...",  // S_HUB_FUN_HINT
    "あそび  %ld",  // S_FUN_TITLE_FMT
    "はたけ",  // S_FUN_GARDEN
    "つり",  // S_FUN_FISH
    "ほりだし",  // S_FUN_MINE
    "おたから",  // S_FUN_QUEST
    "くさ むし じめん どく フェアリー",  // S_NEED_GARDEN
    "みず こおり ドラゴン",  // S_NEED_FISH
    "いわ はがね かくとう ほのお",  // S_NEED_MINE
    "ノーマル ひこう でんき エスパーなど",  // S_NEED_QUEST
    "%uひきいける",  // S_FUN_WHO_FMT
    "%u pt",  // S_PTS_COST_FMT
    "チェスで かった: ラッキー2ばい！",  // S_LUCK_WON
    "チェスした: おまけ+1",  // S_LUCK_PLAYED
    "チェスをすると ラッキー！",  // S_LUCK_NONE
    "だれがいく？",  // S_WHO_GOES
    "たからさがしに おでかけ",  // S_AWAY
    "あと%uふん",  // S_MIN_LEFT_FMT
    "あと%uじかん",  // S_HOURS_LEFT_FMT
    "%uこ とれる",  // S_RIPE_FMT
    "かえってきた！",  // S_QUEST_BACK
    "うえる",  // S_PLANT
    "みずやり",  // S_WATER
    "しゅうかく",  // S_REAP
    "みずやった",  // S_WATERED
    "とれる！",  // S_RIPE
    "じかんが わからない",  // S_TIME_UNSET
    "なげる",  // S_CAST
    "かかるまで まってね...",  // S_WAIT_BITE
    "いま！タッチ",  // S_BITE
    "おおものだ！",  // S_GREAT_CATCH
    "ちいさいのが つれた",  // S_SMALL_CATCH
    "ほる",  // S_DIG
    "いわを タッチ！",  // S_TAP_ROCK
    "しゅっぱつ",  // S_GO_OUT
    "1じかんで もどる",  // S_BACK_IN_HOUR
    "うけとる",  // S_CLAIM
    "もう だれかが でかけてる",  // S_QUEST_BUSY
    "ゲット！",  // S_LOOT
    "ちからのみ",  // S_ITEM_FRUIT_STA
    "ねばりのみ",  // S_ITEM_FRUIT_RES
    "すばやさのみ",  // S_ITEM_FRUIT_VIT
    "きんのみ",  // S_ITEM_FRUIT_GOLD
    "さかな",  // S_ITEM_FISH
    "しんじゅ",  // S_ITEM_PEARL
    "メガのかけら",  // S_ITEM_SHARD
    "みずのたまご",  // S_ITEM_EGG_WATER
    "かせきたまご",  // S_ITEM_EGG_FOSSIL
    "きょうは まんぷく: おやつだけ",  // S_FRUIT_FULL
    "かけら10こで メガストーン",  // S_SHARD_AUTO
    "ちから +3",  // S_FRUIT_STA_UP
    "ねばり +3",  // S_FRUIT_RES_UP
    "はやさ +3",  // S_FRUIT_VIT_UP
    "ぜんぶ+3 うれしい！",  // S_FRUIT_GOLD_UP
    "うれしい！",  // S_PEARL_HAPPY
    "おなかいっぱい！",  // S_FISH_YUM
    "まきば",  // S_HUB_FARM
    "%uひき",  // S_FARM_SUB_FMT
    "もどす",  // S_RESTORE
    "x%u",  // S_OWN_FMT
    "とくい: %s・%s",  // S_GOOD_AT_FMT
    "HP%u こうげき%u ぼうぎょ%u はやさ%u",  // S_BASE_FMT
    "ちから%u ねばり%u はやさ%u",  // S_TRAIN_FMT
    "ほかの なかまを ためすか",  // S_GYM_TIP1
    "きのみで きたえよう",  // S_GYM_TIP2
    "バッジ",  // S_ST_BADGES
    "リーグゆうしょう",  // S_ST_CHAMP
    "みつけたもの",  // S_ST_FUN
    "%u時間",  // S_HOURS_FMT
    "%uふん",  // S_MINS_FMT
    "%uポイントでかう？",  // S_BUY_FOR_FMT
    "%u pt つかう？",  // S_SPEND_Q_FMT
    "ポイント  %ld",  // S_BOOK_FMT
    "こんしゅう",  // S_THIS_WEEK
    "チェス +%u (%uかち)",  // S_BOOK_CHESS_FMT
    "さんぽ +%u  そのた +%u",  // S_BOOK_IN_FMT
    "おみせ -%u あそび -%u",  // S_BOOK_OUT_FMT
    "せんしゅう: +%u  -%u",  // S_BOOK_LAST_FMT
    "ポイントは ほとんど チェスから！",  // S_BOOK_CHESS_TOP
    "チェスで もっと ためよう",  // S_BOOK_MORE_CHESS
    "せんしゅう",  // S_WEEK_BANNER
    "チェス +%u、つかった %u",  // S_WEEK_SUM_FMT
    "ホッケー",  // S_HOCKEY_BANNER
    "きょう %uふん、+%uポイント",  // S_HOCKEY_FMT
    "きょう %uふん (もうMAX)",  // S_HOCKEY_MAX_FMT
    "ともだち",  // S_HUB_LINK
    "ボードを ちかづけて",  // S_HUB_LINK_HINT
    "ともだちを さがしてる...",  // S_LINK_WAITING
    "まだ だれもいない",  // S_LINK_NOBODY
    "タッチ: ともだちに",  // S_LINK_TAP
    "ともだち つながった",  // S_LINK_FRIEND_OK
    "ともだち",  // S_LINK_FRIEND
    "つなぎなおす",  // S_LINK_REPAIR
    "とおすぎ",  // S_LINK_FAR
    "こうしんが いる",  // S_LINK_UPDATE
    "%sのトレーナー",  // S_LINK_ASK_FMT
    "ともだちに？",  // S_LINK_ASK2
    "ともだちに なりたいって",  // S_LINK_ASKED2
    "「はい」を まってる...",  // S_LINK_WAIT_YES
    "どっちも おなじ？",  // S_LINK_CODE_HINT
    "%sと ともだちに！",  // S_LINK_DONE_FMT
    "しっぱい... もういちど！",  // S_LINK_FAIL
    "ことわられた",  // S_LINK_SAID_NO
    "つなぎなおす？",  // S_LINK_REPAIR_Q
    "ともだちが いっぱい",  // S_LINK_FULL
    "あそぶ",  // S_FR_PLAY
    "いっしょに ぴょんぴょん",  // S_FR_PLAY_SUB
    "ギフト",  // S_FR_GIFT
    "バッグから",  // S_FR_GIFT_SUB
    "レース",  // S_FR_RACE
    "たいかいの しゅもく",  // S_FR_RACE_SUB
    "ジム",  // S_FR_GYM
    "きみ2 + ともだち1",  // S_FR_GYM_SUB
    "しゃしん",  // S_FR_PHOTO
    "いま %uまい",  // S_FR_PHOTO_SUB_FMT
    "ともだち こうしんがいる",  // S_FR_OLD
    "ふたりで ポケモンにタッチ！",  // S_FR_HIFIVE_HINT
    "ハイタッチ！",  // S_FR_HIFIVE
    "なにをあげる？",  // S_FR_GIFT_PICK
    "バッグが からっぽ",  // S_FR_GIFT_EMPTY
    "これを あげる？",  // S_FR_GIFT_Q
    "あいてを まってる...",  // S_FR_GIFT_WAIT
    "%sから",  // S_FR_GIFT_IN_FMT
    "%sを もらう？",  // S_FR_GIFT_IN2_FMT
    "とどけたよ！",  // S_FR_GIFT_SENT
    "うけとられず: バッグに もどった",  // S_FR_GIFT_BACK
    "%sゲット！",  // S_FR_GIFT_GOT_FMT
    "%s: レースしよう",  // S_FR_RACE_IN_FMT
    "%s: ジムへいこう",  // S_FR_GYM_IN_FMT
    "%s - いく？",  // S_FR_GO_Q_FMT
    "ともだちを まってる...",  // S_FR_WAIT_FRIEND
    "ともだちは いそがしい",  // S_FR_BUSY
    "あいてのポケモンは いま いけない",  // S_FR_CANT
    "ともだちが かえった",  // S_FR_GONE
    "まきばから 1ぴき えらぶ",  // S_PICK_ONE
    "ふたりでかった！",  // S_FR_WON
    "こんかいは まけた",  // S_FR_LOST
    "しゃしんは まだ",  // S_FR_NO_PHOTOS
    "はしる",  // S_FR_RUN
    "キャッチ",  // S_FR_CATCH
    "ダンス！",  // S_FR_DANCE
    "あう",  // S_LINK_TITLE
    "あう・おてがみ",  // S_HUB_FRIENDS_SUB
    "はがき・ギフトなど",  // S_ML_READY
    "まず1かい あってね",  // S_ML_NEED_MEET
    "ともだちは まだ",  // S_ML_NO_FRIENDS
    "つうしん",  // S_ML_SYNC
    "すぐ つうしん",  // S_ML_SYNCING
    "おでかけ",  // S_ML_VISIT
    "あいぼうを おくる",  // S_ML_VISIT_SUB
    "はがき",  // S_ML_CARD
    "ポケモンが とどけるよ",  // S_ML_CARD_SUB
    "ギフト",  // S_ML_GIFT
    "%uこ とどけてる",  // S_ML_ONWAY_FMT
    "だれが とどける？",  // S_ML_PICK_MSGR
    "なんて かく？",  // S_ML_PICK_PHRASE
    "えを えらぼう",  // S_ML_PICK_STICKER
    "%sが とどけるよ",  // S_ML_CARRIES_FMT
    "おくる？",  // S_ML_SEND_Q
    "%sへ いく？",  // S_ML_VISIT_Q_FMT
    "おくった！ つぎの つうしんで とどくよ",  // S_ML_SENT
    "てがみが いっぱい。まってね",  // S_ML_FULL
    "おでかけは またあした",  // S_ML_LIMIT
    "%sから:",  // S_ML_FROM_CARD_FMT
    "%sから ギフト:",  // S_ML_FROM_GIFT_FMT
    "%sの %sが あそびにきた！",  // S_ML_VISITED_FMT
    "ギフトが バッグに もどってきた",  // S_ML_BACK
    "タッチでひらく",  // S_ML_TAP
    "ハロー！",  // S_PH_HELLO
    "あいたいな",  // S_PH_MISS
    "あそぼう！",  // S_PH_PLAY
    "またあした！",  // S_PH_TOMORROW
    "おはよう！",  // S_PH_MORNING
    "いいゆめみてね",  // S_PH_DREAMS
    "ありがとう！",  // S_PH_THANKS
    "がんばって！",  // S_PH_CHEER
    "ハッピーバースデー",  // S_PH_BIRTHDAY
    "たのしい いちにち！",  // S_PH_HAPPY
    "きょうチェスで かった！",  // S_PH_CHESS
    "ポケモンが しんかした！",  // S_PH_EVOLVED
    "セーブ",  // S_BACKUP
    "セーブする",  // S_BK_SAVE
    "バックアップする？",  // S_BK_SAVE_Q
    "セーブした！",  // S_BK_SAVED
    "セーブしっぱい",  // S_BK_FAIL
    "ごほうび",  // S_REWARD_BANNER
    "+%uポイント (きょう%u)",  // S_REWARD_FMT
    "ホッケー +%u  ごほうび +%u",  // S_BOOK_EXTRA_FMT
    "ねてるあいだは しんかできない",  // S_EVO_ASLEEP
    "つぎのすがたは まきばに いるよ",  // S_EVO_FARM
    "まちを かえたよ",  // S_PLACE_OK
    "まち みつからない",  // S_PLACE_BAD
    "ねばりアップ",  // S_ITEM_POTION_END
    "大",  // S_VOL_HIGH
    "中",  // S_VOL_MED
    "小",  // S_VOL_LOW
    "%uじかん%uふんで Lv.%u",  // S_NEXT_LVL_H_FMT
    "まず WI-FIを せってい",  // S_ML_NO_WIFI
    "ポケモンを 10ぴき とうろく",  // S_UNLOCK_EASY_HINT
    "ミント",  // S_ITEM_MINT
    "おなじポケモンが まきばにいる",  // S_FARM_HAS_ONE
    "こうかん",  // S_FR_TRADE
    "まきばの ポケモンを こうかん",  // S_FR_TRADE_SUB
    "%sが こうかんしたいって",  // S_FR_TRADE_IN_FMT
    "こうかん！",  // S_FR_TRADE_GO
    "%sが きた！",  // S_FR_TRADE_GOT_FMT
    "こんかいは こうかんなし",  // S_FR_TRADE_NO
    "%sは もう もってる",  // S_FR_TRADE_HAS_FMT
    "ちがう ポケモンを えらんでね",  // S_FR_TRADE_SAME
    "いろちがいアメ",  // S_ITEM_SHINY_CANDY
    "%sが いろちがいに なった！",  // S_SHINY_NOW_FMT
    "いろちがいの すがたが ない",  // S_NO_SHINY_ART
    "おうちに さそう",  // S_G_INVITE
    "さそえるよ",  // S_G_READY
    "%sの へんじは %uじまで",  // S_G_WAIT_FMT
    "%sの へんじまち",  // S_G_LATE_FMT
    "%sが あそびに きてるよ",  // S_G_STAYING_FMT
    "%sは またこんど",  // S_G_DECLINED_FMT
    "あと%uじかん",  // S_G_AGAIN_FMT
    "%sは いどう中",  // S_G_TRAVEL_FMT
    "%s あと%u時間",  // S_G_AT_FMT
    "%sは %sの家",  // S_G_AWAY_FMT
    "いちにち あそぶ",  // S_G_STAY
    "おとまり",  // S_G_NIGHT
    "いっしょに おしごと",  // S_G_WORK
    "きょうの %uじに かえる",  // S_G_TODAY_FMT
    "あしたの %uじに かえる",  // S_G_TOMORROW_FMT
    "あさっての %uじに かえる",  // S_G_LATER_FMT
    "%uじから",  // S_G_FROM_FMT
    "%sを さそう？",  // S_G_ASK_FMT
    "%sから ポケモンに おさそい！",  // S_G_INVITED_FMT
    "えらぶ",  // S_G_PICK
    "またこんど",  // S_G_NEXT_TIME
    "%sを %sの家へ？",  // S_G_GO_FMT
    "あたらしい あいぼう",  // S_G_NEW_COMP
    "こうたいできる なかまが いないよ",  // S_G_NEED_COMP
    "%sの %sが あそびに きた！",  // S_GS_WELCOME
    "またね！",  // S_GS_BYE
    "ともだちと あそびたいな",  // S_GS_WAIT
    "ただいま！",  // S_GS_BACK
    "%uかい ゴールしたよ！",  // S_GS_GOALS
    "あかりのそばで ねたよ",  // S_GS_BEDS
    "れんがを %uこ つんだよ！",  // S_GS_BRICKS
    "GO PLUS",  // S_HUB_PGO
    "じどうでつかまえる",  // S_HUB_PGO_HINT
    "ON",  // S_PGO_ON
    "OFF",  // S_PGO_OFF
    "オフ",  // S_PGO_ST_OFF
    "SDカードがない",  // S_PGO_ST_NO_SD
    "secrets.csvがない",  // S_PGO_ST_NO_SECRETS
    "Bluetoothエラー",  // S_PGO_ST_FAILED
    "おやすみ中（ともだち）",  // S_PGO_ST_PAUSED
    "スマホをまってる",  // S_PGO_ST_WAITING
    "せつぞく中…",  // S_PGO_ST_HANDSHAKE
    "つながった",  // S_PGO_ST_CONNECTED
    "ゲット%u まわす%u にげた%u",  // S_PGO_TODAY_FMT
    "ポイント%u/%u どうぐ%u/%u",  // S_PGO_PTS_FMT
    "%u:%02uでオフ",  // S_PGO_IDLE_FMT
    "でんちをつかう",  // S_PGO_BATTERY
    "スマホがないのでオフ",  // S_PGO_AUTO_OFF
    "GO Plusが%sをみつけた！",  // S_PGO_ITEM_FMT
    "つかまえにいこう！",  // S_SAY_PGO_HI
    "バッグがいっぱい！",  // S_SAY_PGO_BAG
    "もうはいらない！",  // S_SAY_PGO_BOX
    "ボールがない！",  // S_SAY_PGO_BALLS
    "%uひきゲット、%uかいまわした！",  // S_SAY_PGO_AWAY_FMT
    "さんぽ +%u GO+ +%u そのた +%u",  // S_BOOK_IN_PGO_FMT
  },
  // ---------------- KO ----------------
  {
    "진화 중!",  // S_EVOLVING
    "냠냠!",  // S_EATING
    "마음에 들어해요!",  // S_LIKES
    "배고파요!",  // S_HUNGRY
    "목욕이 필요해요!",  // S_NEEDS_BATH
    "지쳤어요...",  // S_EXHAUSTED
    "슬퍼해요...",  // S_SAD
    "조금 통통해요...",  // S_CHUBBY
    "이로치예요!!",  // S_IS_SHINY
    "행복해요",  // S_HAPPY
    "고마워! 농장에서 만나요",  // S_FAREWELL
    "가출했어요...",  // S_RUNAWAY
    "잘 가! 손을 흔들며...",  // S_GOODBYE
    "알",  // S_EGG_HDR
    "전설의 알!?",  // S_EGG_LEGEND
    "희귀한 알!",  // S_EGG_RARE
    "알을 톡톡...",  // S_EGG_TOUCH
    "움직여요!",  // S_EGG_MOVES
    "거의 다 됐어요!",  // S_EGG_ALMOST
    "도감 %u/1025",  // S_POKEDEX_FMT
    "%s%s Lv.%u",  // S_NAME_FMT
    "%s 놓아줄까요?",  // S_RELEASE_FMT
    "예",  // S_YES
    "아니오",  // S_NO
    "설정",  // S_SET_TIME
    "위로 밀기: 뒤로",  // S_CLOCK_CANCEL
    "언어",  // S_LANG_LABEL
    "메달!",  // S_MEDAL_BANNER
    "최고예요!",  // S_GREAT
    "%u일 연속!",  // S_STREAK_DAYS_FMT
    "연속 %u  최고 %u",  // S_STREAK_FMT
    "유대감",  // S_VIN
    "나이 %lu일",  // S_INFO_FMT
    "이름 탭: 이름변경",  // S_RENAME_HINT
    "능력",  // S_BATTLE
    "힘",  // S_STAT_ATK
    "체력",  // S_STAT_DEF
    "속도",  // S_STAT_SPE
    "무게",  // S_STAT_WGT
    "메달 %d/%d",  // S_MEDALS_FMT
    "탭: 뒤로",  // S_BACK
    "이름:",  // S_NAME
    "탭: 뒤로",  // S_DETAIL_BACK
    "포만",  // S_BAR_FOOD
    "기분",  // S_BAR_JOY
    "기력",  // S_BAR_ENE
    "청결",  // S_BAR_HYG
    "진행도",  // S_PROGRESS
    "Lv.%u",  // S_LVL_FMT
    "%u분 후 Lv.%u",  // S_NEXT_LVL_FMT
    "진화",  // S_EVO_LABEL
    "최종 형태",  // S_FINAL_FORM
    "진화 준비 완료!",  // S_EVO_READY
    "진화하려면 전부 40 이상",  // S_EVO_BLOCKED
    "%u일 %u시간 후 진화",  // S_EVO_IN_FMT
    "실수: %u",  // S_MISTAKES_FMT
    "소리 켬",  // S_SND_ON
    "소리 끔",  // S_SND_OFF
    "진화!",  // S_EVO_TAP
    "%s 농장에 가고 싶대요",  // S_FAREWELL_BTN
    "%s가 버려진 기분이래요...",  // S_RUNAWAY_BTN
    "진화할까요?",  // S_EVO_Q
    "형태 유지",  // S_EVO_KEEP
    "농장으로 보낼까요?",  // S_FAR_Q
    "농장으로",  // S_FAR_GO
    "계속 함께",  // S_FAR_STAY
    "스타터를 선택하세요",  // S_CHOOSE_STARTER
    "스프라이트 없음",  // S_NO_SPRITES
    "SD 카드에 넣어주세요",  // S_LOAD_SPRITES
    "아파요...",  // S_SICK
    "보관",  // S_COLLECT
    "놓아주기",  // S_RELEASE
    "농장 %u",  // S_FARM_FMT
    "농장이 비었어요",  // S_FARM_EMPTY
    "데려오기",  // S_SWAP
    "먼저 알을 부화시켜요",  // S_HATCH_FIRST
    "농장으로 출발!",  // S_TO_FARM
    "SD 카드가 필요해요",  // S_NEED_SD
    "관동",  // S_REGION_1
    "성도",  // S_REGION_2
    "호연",  // S_REGION_3
    "신오",  // S_REGION_4
    "하나",  // S_REGION_5
    "칼로스",  // S_REGION_6
    "알로라",  // S_REGION_7
    "가라르",  // S_REGION_8
    "팔데아",  // S_REGION_9
    "상점  %ld",  // S_SHOP_FMT
    "가방",  // S_BAG
    "사탕",  // S_ITEM_CANDY
    "약",  // S_ITEM_MEDICINE
    "힘 물약",  // S_ITEM_POTION_STR
    "속도 물약",  // S_ITEM_POTION_SPD
    "부적",  // S_ITEM_SHINY_CHARM
    "알",  // S_ITEM_EGG_COMMON
    "희귀한 알",  // S_ITEM_EGG_RARE
    "전설의 알",  // S_ITEM_EGG_LEGEND
    "샀어요!",  // S_BOUGHT
    "포인트가 부족해요",  // S_NO_POINTS
    "다 썼어요 - 상점",  // S_NONE_LEFT
    "완료!",  // S_USED
    "이미 최대예요",  // S_MAXED
    "안 아파요",  // S_NOT_SICK
    "다음 알에 쓰여요",  // S_CHARM_AUTO
    "파트너가 없을 때만",  // S_EGG_NEED_EMPTY
    "파트너 없음",  // S_NO_PARTNER
    "알을 골라요",  // S_PICK_EGG
    "상점",  // S_GO_SHOP
    "%u판 %u승",  // S_REPORT_FMT
    "+%ld 포인트",  // S_REPORT_PTS_FMT
    "신기록!",  // S_REPORT_BEST
    "WI-FI",  // S_WIFI_SETUP
    "휴대폰: TamaPoke 연결",  // S_WIFI_HINT1
    "192.168.4.1 열기",  // S_WIFI_HINT2
    "Wi-Fi 저장됨",  // S_WIFI_SAVED
    "체스 동기화 중...",  // S_SYNCING
    "동기화 실패",  // S_SYNC_FAIL
    "새해 복 많이 받아!",  // S_HOL_NEWYEAR
    "즐거운 설날!",  // S_HOL_CNY
    "즐거운 대보름!",  // S_HOL_LANTERN
    "즐거운 밸런타인!",  // S_HOL_VALENTINE
    "즐거운 부활절!",  // S_HOL_EASTER
    "어머니날 축하해요!",  // S_HOL_MOTHER
    "즐거운 단오!",  // S_HOL_DRAGONBOAT
    "아버지날 축하해요!",  // S_HOL_FATHER
    "즐거운 캐나다 데이!",  // S_HOL_CANADA
    "즐거운 추석!",  // S_HOL_MIDAUTUMN
    "즐거운 추수감사절!",  // S_HOL_THANKSGIVING
    "즐거운 핼러윈!",  // S_HOL_HALLOWEEN
    "메리 크리스마스!",  // S_HOL_CHRISTMAS
    "생일 축하해 %s!",  // S_HOL_BIRTHDAY
    "%s 도감 완성!",  // S_REGION_DONE_FMT
    "+%d점  이로치 알!",  // S_REGION_REWARD_FMT
    "이로치 전설알",  // S_ITEM_EGG_REGION
    "비가 좋아!",  // S_WX_LIKE_RAIN
    "비는 싫어...",  // S_WX_HATE_RAIN
    "눈이다! 야호!",  // S_WX_LIKE_SNOW
    "덜덜... 추워",  // S_WX_COLD
    "햇살이 따뜻해!",  // S_WX_LIKE_SUN
    "오늘 걸음 %lu",  // S_STEPS_FMT
    "앨범",  // S_ALBUM
    "앨범 %d",  // S_ALBUM_FMT
    "아직 추억이 없어요",  // S_ALBUM_EMPTY
    "농장에서 은퇴했어요",  // S_END_FAREWELL
    "가출했어요",  // S_END_RUNAWAY
    "놓아줬어요",  // S_END_RELEASE
    "농장에 갔어요",  // S_END_FARM
    "느긋함",  // S_NAT_EASY
    "먹보",  // S_NAT_GLUTTON
    "개구쟁이",  // S_NAT_PLAYFUL
    "깔끔함",  // S_NAT_TIDY
    "게으름",  // S_NAT_LAZY
    "좋은 아침!",  // S_SAY_MORNING
    "슬슬 졸려...",  // S_SAY_NIGHT
    "나무열매 먹고 싶어...",  // S_SAY_HUNGRY
    "목욕할까?",  // S_SAY_DIRTY
    "나랑 놀아줘!",  // S_SAY_BORED
    "너무 피곤해...",  // S_SAY_TIRED
    "%u판이나 이겼네!",  // S_SAY_CHESS_WIN_FMT
    "어제 체스 잘했어!",  // S_SAY_CHESS_PLAYED
    "%s, 사랑해!",  // S_SAY_LOVE
    "안녕!",  // S_SAY_HI
    "배에서 꼬르륵~",  // S_SAY_GLUTTON
    "같이 놀자!",  // S_SAY_PLAYFUL
    "깨끗한 게 좋아",  // S_SAY_TIDY
    "5분만 더",  // S_SAY_LAZY
    "참 좋은 날이야",  // S_SAY_EASY
    "리본",  // S_ACC_BOW
    "꽃",  // S_ACC_FLOWER
    "모자",  // S_ACC_CAP
    "마녀 모자",  // S_ACC_WITCH
    "실크햇",  // S_ACC_TOPHAT
    "왕관",  // S_ACC_CROWN
    "액세서리",  // S_ACCESSORIES
    "보유",  // S_OWNED
    "착용 중",  // S_WEARING
    "착용!",  // S_PUT_ON
    "벗었어요",  // S_TAKE_OFF
    "%s 놀러 왔어요!",  // S_VISIT_FMT
    "백업이 없어요",  // S_NO_BACKUP
    "백업을 복원할까요?",  // S_RESTORE_Q
    "복원 중...",  // S_RESTORING
    "기분 좋아~",  // S_SAY_STROKE
    "농장 수확!",  // S_HARVEST
    "+%u점",  // S_HARVEST_PTS_FMT
    "헤헤~",  // S_SAY_HEAD
    "키득키득!",  // S_SAY_BELLY
    "하하, 간지러워!",  // S_SAY_TICKLE
    "에이, 그만해!",  // S_SAY_ANNOYED
    "빙글빙글!",  // S_SAY_SPIN
    "맛있어!",  // S_SAY_YUM
    "재밌어!",  // S_SAY_FUN
    "*기지개 쭉*",  // S_SAY_STRETCH
    "혼자 약 먹었어!",  // S_SAY_SELFMED
    "진화 물약",  // S_ITEM_POTION_EVO
    "지금은 필요없어요",  // S_CANT_USE
    "잠김",  // S_REGION_LOCKED
    "알 포켓몬 모두 등록하기:",  // S_UNLOCK_HINT
    "새 지역 오픈!",  // S_REGION_UNLOCK
    "기력이 %u%% 천천히 줄어요",  // S_FX_STA_FMT
    "기분이 %u%% 천천히 줄어요",  // S_FX_VIT_FMT
    "아플 확률 %u%% 줄어요",  // S_FX_RES_FMT
    "%u월%u일",  // S_DATE_FMT
    "일",  // S_WD_0
    "월",  // S_WD_1
    "화",  // S_WD_2
    "수",  // S_WD_3
    "목",  // S_WD_4
    "금",  // S_WD_5
    "토",  // S_WD_6
    "기록",  // S_STATS
    "키운 수",  // S_ST_RAISED
    "도감",  // S_ST_DEX
    "이로치",  // S_ST_SHINY
    "열린 지역",  // S_ST_UNLOCKED
    "완성한 지역",  // S_ST_DONE
    "최고 연속",  // S_ST_STREAK
    "메달",  // S_ST_MEDALS
    "걸음 수",  // S_ST_STEPS
    "체스 포인트",  // S_ST_CHESS
    "농장",  // S_ST_FARM
    "탭: 열기",  // S_TAP_OPEN
    "지금 동기화",  // S_SYNC_NOW
    "새 게임 없음",  // S_SYNC_NONE
    "chess.com 이름도 설정",  // S_WIFI_HINT3
    "WI-FI에서 chess.com 이름 설정",  // S_NEED_CHESS
    "만 걸음 달성! +10점",  // S_SAY_STEP_BONUS
    "활동",  // S_HUB_TITLE
    "대회",  // S_HUB_SPORTS
    "이기면 메가스톤!",  // S_HUB_SPORTS_HINT
    "자는 중...",  // S_ASLEEP
    "오른쪽 밀기: 뒤로",  // S_SWIPE_R_BACK
    "메가스톤",  // S_ITEM_MEGA_STONE
    "메가%s%s",  // S_MEGA_NAME_FMT
    "메가진화 못해요",  // S_MEGA_NO_FORM
    "이미 메가진화",  // S_MEGA_ALREADY
    "메가진화했다!",  // S_SAY_MEGA
    "원래 모습으로!",  // S_SAY_MEGA_END
    "100m 달리기",  // S_EV_SPRINT
    "허들",  // S_EV_HURDLES
    "50m 수영",  // S_EV_SWIM
    "멀리뛰기",  // S_EV_LONGJUMP
    "높이뛰기",  // S_EV_HIGHJUMP
    "속도가 중요해요",  // S_HOW_SPRINT
    "속도와 점프력",  // S_HOW_HURDLES
    "속도와 체력",  // S_HOW_SWIM
    "힘과 속도",  // S_HOW_LONGJUMP
    "힘이 중요해요",  // S_HOW_HIGHJUMP
    "탭: 시작",  // S_TAP_START
    "출발!",  // S_GO
    "금메달!",  // S_GOLD
    "은메달",  // S_SILVER
    "동메달",  // S_BRONZE
    "메가스톤을 받았어요!",  // S_GOT_STONE
    "오늘 메가스톤은 받았어요",  // S_STONE_TODAY
    "%u.%u s",  // S_SECS_FMT
    "%u.%02u m",  // S_METERS_FMT
    "상대: %s, %s",  // S_VS_FMT
    "지쳤어요",  // S_TOO_TIRED
    "나",  // S_YOU
    "보너스: 전기, 격투",  // S_BONUS_SPRINT
    "보너스: 격투, 벌레",  // S_BONUS_HURDLES
    "보너스: 물, 얼음",  // S_BONUS_SWIM
    "보너스: 격투, 비행",  // S_BONUS_LONGJUMP
    "보너스: 비행, 에스퍼",  // S_BONUS_HIGHJUMP
    "나 +%u%%",  // S_BONUS_UP_FMT
    "나 -%u%%",  // S_BONUS_DOWN_FMT
    "풀숲에서 발견: ",  // S_GRASS_FOUND
    "휴대폰 걸음 코드",  // S_ST_PHONE
    "역도",  // S_EV_LIFT
    "암벽등반",  // S_EV_CLIMB
    "다이빙",  // S_EV_DIVE
    "스케이트",  // S_EV_SKATE
    "횃불 달리기",  // S_EV_TORCH
    "산길 달리기",  // S_EV_TRAIL
    "힘이 중요해요",  // S_HOW_LIFT
    "힘과 속도",  // S_HOW_CLIMB
    "기술이 중요해요",  // S_HOW_DIVE
    "속도가 중요해요",  // S_HOW_SKATE
    "체력이 중요해요",  // S_HOW_TORCH
    "골고루 필요해요",  // S_HOW_TRAIL
    "보너스: 격투, 강철, 바위",  // S_BONUS_LIFT
    "보너스: 바위, 땅, 벌레",  // S_BONUS_CLIMB
    "보너스: 물, 에스퍼, 비행",  // S_BONUS_DIVE
    "보너스: 얼음, 페어리",  // S_BONUS_SKATE
    "보너스: 불꽃, 드래곤",  // S_BONUS_TORCH
    "보너스: 악, 고스트, 독",  // S_BONUS_TRAIL
    "%u kg",  // S_KG_FMT
    "%u.%u점",  // S_PTS_FMT
    "%u:%02u",  // S_MINSEC_FMT
    "체육관",  // S_GYMS
    "%s 체육관",  // S_GYMS_TITLE_FMT
    "배지 %u/8",  // S_BADGES_FMT
    "리그",  // S_LEAGUE
    "챔피언",  // S_CHAMPION
    "밀기: 지역 바꾸기",  // S_GYMS_HINT
    "먼저 배지 8개를 모아요",  // S_LEAGUE_LOCKED
    "오늘은 이미 도전했어요",  // S_GYM_TRIED
    "이전 배지를 먼저 받아요",  // S_GYM_NEED_BADGE
    "농장에 2마리 필요",  // S_NEED_FARM2
    "사천왕",  // S_ELITE
    "챔피언",  // S_CHAMP_ROLE
    "도전",  // S_CHALLENGE
    "재도전",  // S_REMATCH
    "둘 골라요",  // S_PICK_TWO
    "다음",  // S_NEXT
    "출전 순서",  // S_LINEUP
    "내 포켓몬을 탭해 교체",  // S_LINEUP_HINT
    "시작",  // S_START
    "%s  라운드 %u/3",  // S_ROUND_FMT
    "이겼어요!",  // S_ROUND_WON
    "졌어요",  // S_ROUND_LOST
    "탭: 계속",  // S_TAP_NEXT
    "%s 획득!",  // S_GOT_BADGE_FMT
    "추가: %s",  // S_ALSO_GOT_FMT
    "졌어요. 내일 다시 도전!",  // S_GYM_LOST
    "챔피언!",  // S_LEAGUE_WON
    "리그 종료. 내일 다시 도전!",  // S_LEAGUE_LOST
    "노말",  // S_TY_NORMAL
    "불꽃",  // S_TY_FIRE
    "물",  // S_TY_WATER
    "풀",  // S_TY_GRASS
    "전기",  // S_TY_ELECTRIC
    "얼음",  // S_TY_ICE
    "격투",  // S_TY_FIGHTING
    "독",  // S_TY_POISON
    "땅",  // S_TY_GROUND
    "비행",  // S_TY_FLYING
    "에스퍼",  // S_TY_PSYCHIC
    "벌레",  // S_TY_BUG
    "바위",  // S_TY_ROCK
    "고스트",  // S_TY_GHOST
    "드래곤",  // S_TY_DRAGON
    "악",  // S_TY_DARK
    "강철",  // S_TY_STEEL
    "페어리",  // S_TY_FAIRY
    "배지 %u개",  // S_BADGES_TOTAL_FMT
    "놀이",  // S_HUB_FUN
    "낚시, 키우기, 캐기...",  // S_HUB_FUN_HINT
    "놀이  %ld",  // S_FUN_TITLE_FMT
    "과수원",  // S_FUN_GARDEN
    "낚시",  // S_FUN_FISH
    "광산",  // S_FUN_MINE
    "보물찾기",  // S_FUN_QUEST
    "풀 벌레 땅 독 페어리",  // S_NEED_GARDEN
    "필요: 물 얼음 드래곤",  // S_NEED_FISH
    "필요: 바위 강철 격투 불꽃",  // S_NEED_MINE
    "노말 비행 전기 에스퍼 고스트 악",  // S_NEED_QUEST
    "%u마리 가능",  // S_FUN_WHO_FMT
    "%u점",  // S_PTS_COST_FMT
    "체스 승리: 행운 2배!",  // S_LUCK_WON
    "체스 했어요: 보상 +1",  // S_LUCK_PLAYED
    "체스를 두면 행운이 와요",  // S_LUCK_NONE
    "누가 갈까?",  // S_WHO_GOES
    "보물 찾으러 나갔어요",  // S_AWAY
    "%u분 남음",  // S_MIN_LEFT_FMT
    "%u시간 남음",  // S_HOURS_LEFT_FMT
    "%u개 익음",  // S_RIPE_FMT
    "돌아왔어요! 받기",  // S_QUEST_BACK
    "심기",  // S_PLANT
    "물주기",  // S_WATER
    "수확",  // S_REAP
    "물 줬어요",  // S_WATERED
    "익었다!",  // S_RIPE
    "아직 시계 설정 전",  // S_TIME_UNSET
    "던지기",  // S_CAST
    "물고기를 기다려요...",  // S_WAIT_BITE
    "지금! 탭!",  // S_BITE
    "큰 걸 낚았다!",  // S_GREAT_CATCH
    "작은 물고기네",  // S_SMALL_CATCH
    "캐기",  // S_DIG
    "바위를 톡톡!",  // S_TAP_ROCK
    "출발",  // S_GO_OUT
    "1시간 후 돌아와요",  // S_BACK_IN_HOUR
    "받기",  // S_CLAIM
    "이미 누가 나가 있어요",  // S_QUEST_BUSY
    "획득",  // S_LOOT
    "힘 열매",  // S_ITEM_FRUIT_STA
    "체력 열매",  // S_ITEM_FRUIT_RES
    "속도 열매",  // S_ITEM_FRUIT_VIT
    "황금 열매",  // S_ITEM_FRUIT_GOLD
    "물고기",  // S_ITEM_FISH
    "진주",  // S_ITEM_PEARL
    "메가스톤 조각",  // S_ITEM_SHARD
    "물타입 알",  // S_ITEM_EGG_WATER
    "화석 알",  // S_ITEM_EGG_FOSSIL
    "오늘은 배불러요: 간식만",  // S_FRUIT_FULL
    "조각 10개 = 메가스톤 1개",  // S_SHARD_AUTO
    "힘 +3",  // S_FRUIT_STA_UP
    "체력 +3",  // S_FRUIT_RES_UP
    "속도 +3",  // S_FRUIT_VIT_UP
    "모두 +3, 신난다!",  // S_FRUIT_GOLD_UP
    "기뻐해요!",  // S_PEARL_HAPPY
    "냠냠, 배불러!",  // S_FISH_YUM
    "농장",  // S_HUB_FARM
    "포켓몬 %u마리",  // S_FARM_SUB_FMT
    "복원",  // S_RESTORE
    "x%u",  // S_OWN_FMT
    "특기: %s, %s",  // S_GOOD_AT_FMT
    "HP %u  공격 %u  방어 %u  속도 %u",  // S_BASE_FMT
    "힘 %u  체력 %u  속도 %u",  // S_TRAIN_FMT
    "다른 팀원으로 바꾸거나,",  // S_GYM_TIP1
    "열매로 훈련해 봐요",  // S_GYM_TIP2
    "배지",  // S_ST_BADGES
    "리그 우승",  // S_ST_CHAMP
    "놀이 수확",  // S_ST_FUN
    "%u시간",  // S_HOURS_FMT
    "%u분",  // S_MINS_FMT
    "%u점에 살까요?",  // S_BUY_FOR_FMT
    "%u점 쓸까요?",  // S_SPEND_Q_FMT
    "포인트  %ld",  // S_BOOK_FMT
    "이번 주",  // S_THIS_WEEK
    "체스 +%u (%u승)",  // S_BOOK_CHESS_FMT
    "걸음 +%u  기타 +%u",  // S_BOOK_IN_FMT
    "상점 -%u  놀이 -%u",  // S_BOOK_OUT_FMT
    "지난주: +%u  -%u",  // S_BOOK_LAST_FMT
    "포인트 대부분이 체스에서!",  // S_BOOK_CHESS_TOP
    "체스를 두면 더 벌어요",  // S_BOOK_MORE_CHESS
    "지난주",  // S_WEEK_BANNER
    "체스 +%u, 사용 %u",  // S_WEEK_SUM_FMT
    "하키",  // S_HOCKEY_BANNER
    "오늘 %u분, +%u점",  // S_HOCKEY_FMT
    "오늘 %u분 (최대 달성)",  // S_HOCKEY_MAX_FMT
    "친구",  // S_HUB_LINK
    "기기끼리 가까이 대요",  // S_HUB_LINK_HINT
    "친구를 찾는 중...",  // S_LINK_WAITING
    "아직 아무도 없어요",  // S_LINK_NOBODY
    "탭: 친구 되기",  // S_LINK_TAP
    "친구, 연결됨",  // S_LINK_FRIEND_OK
    "친구",  // S_LINK_FRIEND
    "다시 연결",  // S_LINK_REPAIR
    "너무 멀어",  // S_LINK_FAR
    "업데이트 필요",  // S_LINK_UPDATE
    "%s의 트레이너",  // S_LINK_ASK_FMT
    "친구 할까요?",  // S_LINK_ASK2
    "친구 하고 싶대요",  // S_LINK_ASKED2
    "대답을 기다려요...",  // S_LINK_WAIT_YES
    "양쪽 코드가 같나요?",  // S_LINK_CODE_HINT
    "%s, 이제 친구야!",  // S_LINK_DONE_FMT
    "안 됐어요, 다시 해봐요",  // S_LINK_FAIL
    "거절했어요",  // S_LINK_SAID_NO
    "재연결할까요?",  // S_LINK_REPAIR_Q
    "친구 목록이 꽉 찼어요",  // S_LINK_FULL
    "놀기",  // S_FR_PLAY
    "같이 깡충깡충",  // S_FR_PLAY_SUB
    "선물",  // S_FR_GIFT
    "가방에서",  // S_FR_GIFT_SUB
    "시합",  // S_FR_RACE
    "대회 종목",  // S_FR_RACE_SUB
    "체육관",  // S_FR_GYM
    "나 2 + 친구 1",  // S_FR_GYM_SUB
    "사진",  // S_FR_PHOTO
    "%u장 찍음",  // S_FR_PHOTO_SUB_FMT
    "친구 업데이트 필요",  // S_FR_OLD
    "함께 포켓몬을 탭해요!",  // S_FR_HIFIVE_HINT
    "하이파이브!",  // S_FR_HIFIVE
    "선물 고르기",  // S_FR_GIFT_PICK
    "가방이 비었어요",  // S_FR_GIFT_EMPTY
    "선물할까요?",  // S_FR_GIFT_Q
    "친구를 기다려요...",  // S_FR_GIFT_WAIT
    "%s의 선물",  // S_FR_GIFT_IN_FMT
    "%s. 받을까요?",  // S_FR_GIFT_IN2_FMT
    "선물을 보냈어요!",  // S_FR_GIFT_SENT
    "안 받았어요: 다시 가방에",  // S_FR_GIFT_BACK
    "%s 받았다!",  // S_FR_GIFT_GOT_FMT
    "%s 시합하고 싶대요",  // S_FR_RACE_IN_FMT
    "%s 체육관 가재요",  // S_FR_GYM_IN_FMT
    "%s - 갈까?",  // S_FR_GO_Q_FMT
    "친구를 기다리는 중...",  // S_FR_WAIT_FRIEND
    "친구가 바빠요",  // S_FR_BUSY
    "친구 포켓몬이 지금 못 가요",  // S_FR_CANT
    "친구가 떠났어요",  // S_FR_GONE
    "농장에서 1마리 골라요",  // S_PICK_ONE
    "함께 이겼어요!",  // S_FR_WON
    "이번엔 졌어요",  // S_FR_LOST
    "사진이 없어요",  // S_FR_NO_PHOTOS
    "달려!",  // S_FR_RUN
    "받아!",  // S_FR_CATCH
    "춤추자!",  // S_FR_DANCE
    "만나기",  // S_LINK_TITLE
    "만나기와 편지",  // S_HUB_FRIENDS_SUB
    "방문, 엽서, 선물",  // S_ML_READY
    "먼저 한 번 만나요",  // S_ML_NEED_MEET
    "친구가 없어요",  // S_ML_NO_FRIENDS
    "지금 동기화",  // S_ML_SYNC
    "곧 동기화해요",  // S_ML_SYNCING
    "놀러가기",  // S_ML_VISIT
    "파트너를 보내요",  // S_ML_VISIT_SUB
    "엽서",  // S_ML_CARD
    "배달부가 전해줘요",  // S_ML_CARD_SUB
    "선물",  // S_ML_GIFT
    "%u개 가는 중",  // S_ML_ONWAY_FMT
    "배달부 고르기",  // S_ML_PICK_MSGR
    "뭐라고 쓸까?",  // S_ML_PICK_PHRASE
    "그림 고르기",  // S_ML_PICK_STICKER
    "배달부: %s",  // S_ML_CARRIES_FMT
    "보낼까요?",  // S_ML_SEND_Q
    "%s에게 갈까?",  // S_ML_VISIT_Q_FMT
    "보냈어요! 다음 동기화 때 도착",  // S_ML_SENT
    "편지가 많아요, 잠깐 기다려요",  // S_ML_FULL
    "오늘 방문은 충분해요",  // S_ML_LIMIT
    "%s의 엽서:",  // S_ML_FROM_CARD_FMT
    "%s의 선물:",  // S_ML_FROM_GIFT_FMT
    "%s의 %s 놀러 왔어요!",  // S_ML_VISITED_FMT
    "선물이 가방으로 돌아왔어요",  // S_ML_BACK
    "탭해서 열기",  // S_ML_TAP
    "안녕!",  // S_PH_HELLO
    "보고 싶어!",  // S_PH_MISS
    "같이 놀자!",  // S_PH_PLAY
    "내일 만나!",  // S_PH_TOMORROW
    "좋은 아침!",  // S_PH_MORNING
    "좋은 꿈 꿔!",  // S_PH_DREAMS
    "고마워!",  // S_PH_THANKS
    "넌 할 수 있어!",  // S_PH_CHEER
    "생일 축하해!",  // S_PH_BIRTHDAY
    "최고의 하루였어!",  // S_PH_HAPPY
    "오늘 체스 이겼어!",  // S_PH_CHESS
    "내 포켓몬이 진화했어!",  // S_PH_EVOLVED
    "백업",  // S_BACKUP
    "지금 저장",  // S_BK_SAVE
    "새 백업을 저장할까요?",  // S_BK_SAVE_Q
    "백업 완료",  // S_BK_SAVED
    "백업 실패",  // S_BK_FAIL
    "보상",  // S_REWARD_BANNER
    "+%u점 (오늘 %u점)",  // S_REWARD_FMT
    "하키 +%u  보상 +%u",  // S_BOOK_EXTRA_FMT
    "자는 중엔 진화 못 해요",  // S_EVO_ASLEEP
    "다음 진화형이 농장에 있어요",  // S_EVO_FARM
    "도시 변경됨",  // S_PLACE_OK
    "도시를 못 찾음",  // S_PLACE_BAD
    "체력 물약",  // S_ITEM_POTION_END
    "크게",  // S_VOL_HIGH
    "보통",  // S_VOL_MED
    "작게",  // S_VOL_LOW
    "%u시간 %u분 후 Lv.%u",  // S_NEXT_LVL_H_FMT
    "먼저 WI-FI를 설정해요",  // S_ML_NO_WIFI
    "포켓몬 10마리 등록하기:",  // S_UNLOCK_EASY_HINT
    "민트",  // S_ITEM_MINT
    "농장에 이미 한 마리 있어요",  // S_FARM_HAS_ONE
    "교환",  // S_FR_TRADE
    "농장 포켓몬 교환",  // S_FR_TRADE_SUB
    "%s 님이 교환하고 싶대요",  // S_FR_TRADE_IN_FMT
    "교환!",  // S_FR_TRADE_GO
    "%s 받았어요!",  // S_FR_TRADE_GOT_FMT
    "이번엔 교환 안 했어요",  // S_FR_TRADE_NO
    "%s 님은 이미 있어요",  // S_FR_TRADE_HAS_FMT
    "다른 포켓몬을 골라요",  // S_FR_TRADE_SAME
    "이로치 사탕",  // S_ITEM_SHINY_CANDY
    "%s 이로치가 됐어요!",  // S_SHINY_NOW_FMT
    "이로치 모습이 없어요",  // S_NO_SHINY_ART
    "집에 초대",  // S_G_INVITE
    "초대할 수 있어요",  // S_G_READY
    "%s 답장은 %u시까지",  // S_G_WAIT_FMT
    "%s 답장 기다리는 중",  // S_G_LATE_FMT
    "%s 놀러 왔어요",  // S_G_STAYING_FMT
    "%s 다음에 온대요",  // S_G_DECLINED_FMT
    "%u시간 후에 다시",  // S_G_AGAIN_FMT
    "%s 가는 중",  // S_G_TRAVEL_FMT
    "%s %u시간 남음",  // S_G_AT_FMT
    "%s, %s네 집에 있어요",  // S_G_AWAY_FMT
    "하루 종일",  // S_G_STAY
    "하룻밤 자기",  // S_G_NIGHT
    "함께 일하기",  // S_G_WORK
    "오늘 %u시에 귀가",  // S_G_TODAY_FMT
    "내일 %u시에 귀가",  // S_G_TOMORROW_FMT
    "모레 %u시에 귀가",  // S_G_LATER_FMT
    "%u시부터",  // S_G_FROM_FMT
    "%s 초대할까요?",  // S_G_ASK_FMT
    "%s의 초대가 왔어요!",  // S_G_INVITED_FMT
    "고르기",  // S_G_PICK
    "다음에",  // S_G_NEXT_TIME
    "%s, %s네 집으로?",  // S_G_GO_FMT
    "새 파트너 고르기",  // S_G_NEW_COMP
    "농장 친구가 필요해요",  // S_G_NEED_COMP
    "%s의 %s 놀러 왔어요!",  // S_GS_WELCOME
    "또 봐!",  // S_GS_BYE
    "같이 놀 친구를 기다려요",  // S_GS_WAIT
    "다녀왔어!",  // S_GS_BACK
    "%u골 넣었어!",  // S_GS_GOALS
    "작은 침대 옆에 등이 켜졌어",  // S_GS_BEDS
    "벽돌 %u개 쌓았어!",  // S_GS_BRICKS
    "GO PLUS",  // S_HUB_PGO
    nullptr,  // S_HUB_PGO_HINT (no glyphs in zhfont.h)
    "ON",  // S_PGO_ON
    "OFF",  // S_PGO_OFF
    nullptr,  // S_PGO_ST_OFF (no glyphs in zhfont.h)
    "SD 카드 없음",  // S_PGO_ST_NO_SD
    "secrets.csv 없음",  // S_PGO_ST_NO_SECRETS
    "블루투스 오류",  // S_PGO_ST_FAILED
    "일시정지 (친구)",  // S_PGO_ST_PAUSED
    "폰을 기다리는 중",  // S_PGO_ST_WAITING
    "연결 중...",  // S_PGO_ST_HANDSHAKE
    "연결됨",  // S_PGO_ST_CONNECTED
    nullptr,  // S_PGO_TODAY_FMT (no glyphs in zhfont.h)
    "포인트%u/%u 도구%u/%u",  // S_PGO_PTS_FMT
    nullptr,  // S_PGO_IDLE_FMT (no glyphs in zhfont.h)
    "배터리를 더 써요",  // S_PGO_BATTERY
    nullptr,  // S_PGO_AUTO_OFF (no glyphs in zhfont.h)
    "GO Plus가 %s 찾았어요!",  // S_PGO_ITEM_FMT
    nullptr,  // S_SAY_PGO_HI (no glyphs in zhfont.h)
    "가방이 꽉 찼어요!",  // S_SAY_PGO_BAG
    "더 넣을 수 없어요!",  // S_SAY_PGO_BOX
    "볼이 없어요!",  // S_SAY_PGO_BALLS
    nullptr,  // S_SAY_PGO_AWAY_FMT (no glyphs in zhfont.h)
    "걸음 +%u GO+ +%u 기타 +%u",  // S_BOOK_IN_PGO_FMT
  },
};

// Medal names in their three lengths [language][medal]. nullptr = English.
// Outside CJK, ASCII only (test_i18n.cpp checks it).
static const char *const MED_NAME[LANG_COUNT][MED_COUNT] = {
  { "Lv.10", "Lv.20", "Lv.30", "7 STREAK", "BOND", "TOP FORM", "IN SHAPE",
    "CURED", "SHINY", "LEGEND", "STRONG", "SPEEDY", "30 STREAK", "CHESS WIN", "CHESS RECORD" },
  { "Lv.10", "Lv.20", "Lv.30", "连续7天", "羁绊", "最终形态", "精神饱满",
    "康复", "异色", "传说", "大力士", "飞毛腿", "连续30天", "棋局胜利", "棋艺新高" },
  { "Nv.10", "Nv.20", "Nv.30", "RACHA 7", "VINCULO", "FORMA TOPE", "EN FORMA", "CURADO", "SHINY", "LEYENDA", "FORZUDO", "VELOZ", "RACHA 30", "JAQUE MATE", "NUEVO RECORD" },
  { "Niv.10", "Niv.20", "Niv.30", "SERIE 7", "LIEN", "FORME MAX", "EN FORME", "GUERI", "SHINY", "LEGENDE", "COSTAUD", "RAPIDE", "SERIE 30", "ECHEC ET MAT", "RECORD ECHEC" },
  { "Lv.10", "Lv.20", "Lv.30", "7 SERIE", "BINDUNG", "ENDFORM", "FIT", "GEHEILT", "SHINY", "LEGENDE", "STARK", "FLINK", "30 SERIE", "SCHACHSIEG", "SCHACHREKORD" },
  { "Lv.10", "Lv.20", "Lv.30", "SERIE 7", "LEGAME", "FORMA MAX", "IN FORMA", "GUARITO", "SHINY", "LEGGENDA", "FORTE", "VELOCE", "SERIE 30", "SCACCO MATTO", "NUOVO RECORD" },
  { "Niv.10", "Niv.20", "Niv.30", "SEQ 7", "LACO", "FORMA MAX", "EM FORMA", "CURADO", "SHINY", "LENDA", "FORTE", "VELOZ", "SEQ 30", "XEQUE-MATE", "NOVO RECORDE" },
  { "Lv.10", "Lv.20", "Lv.30", "7にち", "なかよし", "さいしゅう", "げんき", "なおった", "キラキラ", "でんせつ", "パワー", "スピード", "30にち", "チェスでかち", "チェスきろく" },
  { "Lv.10", "Lv.20", "Lv.30", "연속 7일", "유대", "최고 컨디션", "건강함", "완치", "이로치", "전설", "힘장사", "날쌘돌이", "연속 30일", "체스 승리", "체스 신기록" },
};
static const char *const MED_LBL[LANG_COUNT][MED_COUNT] = {
  { "Lv10", "Lv20", "Lv30", "7DAYS", "BOND", "TOP", "FIT",
    "CURED", "SHINY", "LEGEND", "STR", "SPD", "30DAYS", "WIN", "RECORD" },
  { "Lv10", "Lv20", "Lv30", "7天", "羁绊", "最终", "健康",
    "康复", "异色", "传说", "力量", "速度", "30天", "胜利", "新高" },
  { "Nv10", "Nv20", "Nv30", "7DIAS", "VINC", "TOPE", "SANO", "CURA", "SHINY", "LEYEN", "FUE", "VEL", "30DIAS", "MATE", "RECORD" },
  { "Niv10", "Niv20", "Niv30", "7JRS", "LIEN", "MAX", "FORME", "GUERI", "SHINY", "LEGEND", "FOR", "VIT", "30JRS", "MAT", "RECORD" },
  { "Lv10", "Lv20", "Lv30", "7TAGE", "BND", "END", "FIT", "GESUND", "SHINY", "LEGEND", "KRA", "INI", "30TAGE", "SIEG", "REKORD" },
  { "Lv10", "Lv20", "Lv30", "7GG", "LEG", "MAX", "FIT", "SANO", "SHINY", "LEGG.", "FOR", "VEL", "30GG", "VINTO", "RECORD" },
  { "Niv10", "Niv20", "Niv30", "7DIAS", "LACO", "MAX", "FIT", "CURA", "SHINY", "LENDA", "FOR", "VEL", "30DIAS", "MATE", "MARCA" },
  { "Lv10", "Lv20", "Lv30", "7にち", "なかよし", "しんか", "げんき", "なおった", "キラキラ", "でんせつ", "ちから", "はやさ", "30にち", "かち", "きろく" },
  { "Lv10", "Lv20", "Lv30", "7일", "유대", "최고", "건강", "완치", "이로치", "전설", "힘", "속도", "30일", "승리", "신기록" },
};
static const char *const MED_DSC[LANG_COUNT][MED_COUNT] = {
  { "LEVEL 10", "LEVEL 20", "LEVEL 30", "7 DAY STREAK", "MAX BOND", "FINAL FORM", "IN SHAPE",
    "GOT CURED", "SHINY FORM", "LEGENDARY", "STRENGTH 50", "SPEED 50",
    "30DAY STREAK", "WON CHESS", "CHESS RECORD" },
  { "等级 10", "等级 20", "等级 30", "连续 7 天", "羁绊 MAX", "最终进化", "精神饱满",
    "吃药治好病", "异色伙伴", "传说宝可梦", "力量练到 50", "速度练到 50",
    "连续 30 天", "陪伴时下棋赢了", "陪伴时棋艺新高" },
  { "NIVEL 10", "NIVEL 20", "NIVEL 30", "RACHA 7 DIAS", "VINCULO MAX", "FORMA FINAL", "EN FORMA", "SE CURO", "FORMA SHINY", "LEGENDARIO", "FUERZA 50", "RAPIDEZ 50", "RACHA 30 DIAS", "GANO PARTIDA", "RECORD AJEDREZ" },
  { "NIVEAU 10", "NIVEAU 20", "NIVEAU 30", "SERIE 7 JOURS", "LIEN MAX", "FORME FINALE", "EN FORME", "A ETE GUERI", "FORME SHINY", "LEGENDAIRE", "FORCE 50", "VITESSE 50", "SERIE 30 JOURS", "VICT. ECHECS", "RECORD ECHECS" },
  { "LEVEL 10", "LEVEL 20", "LEVEL 30", "7 TAGE SERIE", "MAX BINDUNG", "ENDFORM", "FIT", "GEHEILT", "SHINY-FORM", "LEGENDE", "KRAFT 50", "TEMPO 50", "30 TAGE SERIE", "SCHACHSIEG", "SCHACHREKORD" },
  { "LIVELLO 10", "LIVELLO 20", "LIVELLO 30", "SERIE 7 GIORNI", "LEGAME MAX", "FORMA FINALE", "IN FORMA", "E' GUARITO", "FORMA SHINY", "LEGGENDARIO", "FORZA 50", "VELOCITA 50", "SERIE 30 GIORNI", "VITTORIA", "RECORD SCACCHI" },
  { "NIVEL 10", "NIVEL 20", "NIVEL 30", "SEQ 7 DIAS", "LACO MAX", "FORMA FINAL", "EM FORMA", "FOI CURADO", "FORMA SHINY", "LENDARIO", "FORCA 50", "VELOC. 50", "SEQ 30 DIAS", "VIT. XADREZ", "RECORDE XADREZ" },
  { "レベル 10", "レベル 20", "レベル 30", "7にち れんぞく", "なかよし MAX", "さいしゅうしんか", "げんきいっぱい", "かいふくした", "いろちがい", "でんせつだ！", "ちから 50", "すばやさ 50", "30にち れんぞく", "チェスにかつ", "さいこうきろく" },
  { "레벨 10", "레벨 20", "레벨 30", "연속 7일", "유대감 최대", "최종 진화", "건강함", "약으로 완치", "이로치 포켓몬", "전설 포켓몬", "힘 50", "속도 50", "연속 30일", "체스 승리", "체스 신기록" },
};

// nullptr = not translated: English is used
static inline const char *oIngles(const char *s, const char *en) { return s ? s : en; }

const char *T(StrId id) { return oIngles(STRINGS[gLang][id], STRINGS[LANG_EN][id]); }
const char *medalName(int i)  { return oIngles(MED_NAME[gLang][i], MED_NAME[LANG_EN][i]); }
const char *medalLabel(int i) { return oIngles(MED_LBL[gLang][i], MED_LBL[LANG_EN][i]); }
const char *medalDesc(int i)  { return oIngles(MED_DSC[gLang][i], MED_DSC[LANG_EN][i]); }

// The key is "lang2" and not "lang": with 9 languages English was 1 and Chinese
// 8. Rereading those numbers with the new table would switch the language at once.
void loadLang() {
  Preferences p;
  p.begin("tamapoke", true);  // read only
  uint8_t v = p.getUChar("lang2", LANG_DEFAULT);
  p.end();
  gLang = (v < LANG_COUNT) ? (Lang)v : LANG_DEFAULT;
}

void setLang(Lang l) {
  if (l >= LANG_COUNT) return;
  gLang = l;
  Preferences p;
  p.begin("tamapoke", false);
  p.putUChar("lang2", (uint8_t)l);
  p.end();
}
