// Generated from Docs/features/production/script.md; numbers match tales.md section 5.
#include "StoryTales.h"
#include "FloorGear.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace DiceTable
{
// Use the same atomic replacement as the existing run slot.
namespace RunFile { bool Replace(const FString& Temp,const FString& Target); }

const FTale& Tale(int32 Id)
{
    static const FTale Pages[]={
        // 0
        {{TEXT("抢火那天的账"),TEXT("The Day of the Fire")},EPage::Ledger,ESite::Sweeper,{
            {TEXT("你在灰堆边捡到一本军营账册，记着王庭抢圣火那天的事。"),TEXT("Beside an ash heap you find an army ledger about the day the Ember Court fought for the holy fire.")},
            {TEXT("出发去抢火的士兵 | 三千人"),TEXT("Soldiers sent for the fire | 3,000")},
            {TEXT("傍晚收回来的盔甲 | 三千副"),TEXT("Suits of armor brought back at dusk | 3,000")},
            {TEXT("盔甲里剩下的人 | 一个也没有"),TEXT("Men left inside the armor | none")},
            {TEXT("账官写着：他们一拔剑，身体就化成水往天上流。空盔甲还在往前冲。"),TEXT("The clerk wrote: they drew swords, and their bodies ran like water into the sky. The armor charged on.")},
            {TEXT("账页里夹着一枚赏钱。领赏的人已经在天上，钱没发出去。"),TEXT("A reward coin is tucked in the pages. The man who earned it is up in the sky.")},
        },{
            {{TEXT("收下那枚赏钱"),TEXT("Take the reward coin")},0,20,EGain::None,
             {TEXT("你把钱放进口袋。账官的笔还夹在这一页，墨早就干透。"),TEXT("You pocket the coin. The clerk's pen still marks this page, its ink long dry.")}},
            {{TEXT("撕下账页，点火烤手"),TEXT("Tear out the page and burn it for warmth")},8,0,EGain::None,
             {TEXT("纸烧得很旺，你的手暖和过来。"),TEXT("The paper burns bright, and your hands warm up.")}},
        }},
        // 1
        {{TEXT("张着嘴的战兽"),TEXT("The Open Jaws")},EPage::Prose,ESite::SunBeast,{
            {TEXT("地上躺着一副巨大的兽嘴，皮和身子都没有，只剩骨头和铜嚼环。"),TEXT("A huge pair of jaws lies on the ground. No hide, no body, just bone and a copper bit.")},
            {TEXT("这是王庭拉战车的兽。那天它张嘴去咬人，身子从脖子往后全化掉。"),TEXT("This beast pulled war chariots for the Ember Court. It opened its mouth to bite, and melted from the neck back.")},
            {TEXT("一个驯兽的老人坐在旁边。他说，兽嘴到夜里还会一张一合。"),TEXT("An old beast tamer sits beside it. He says the jaws still open and close at night.")},
            {TEXT("老人指给你看牙缝里卡着的几颗小骰子。"),TEXT("He points to a few small dice stuck between the teeth.")},
            {TEXT("他说那是跟它一起化掉的士兵，后来又从天上掉下来。"),TEXT("Those are soldiers who melted along with it, he says. Later they fell back down from the sky.")},
        },{
            {{TEXT("把手伸进兽嘴掏骰子"),TEXT("Reach into the jaws for the dice")},-6,0,EGain::Dice,
             {TEXT("断牙划开你的手臂。掏出来的小骰子里都关着一个士兵，你挑一颗带走。"),TEXT("A broken tooth slices your arm. Each small die holds a soldier. You pick one to take.")}},
            {{TEXT("靠着兽嘴边的余温歇一会儿"),TEXT("Rest by the warmth of the jaws")},6,0,EGain::None,
             {TEXT("兽嘴合上一次，又慢慢张开。你的腿不再发酸。"),TEXT("The jaws close once and slowly open again. Your legs stop aching.")}},
        }},
        // 2
        {{TEXT("炮手儿子的信"),TEXT("The Gunner's Son")},EPage::Letter,ESite::Netter,{
            {TEXT("晾网架上钉着一封信，纸被海水泡得起皱。"),TEXT("A letter is nailed to a net rack, its paper wrinkled by seawater.")},
            {TEXT("看到信的人：两支舰队开炮那天，点火的人是我父亲。"),TEXT("To whoever reads this: the day the two fleets opened fire, my father lit the fuse.")},
            {TEXT("炮一响，父亲、船和海水一起往天上飞，到现在海水还在倒流。"),TEXT("The cannon roared, and he, the ship and the sea flew into the sky. The water still flows up.")},
            {TEXT("天上时常掉下小骰子。我张网接住，贴到耳朵上，能听见里面有人说话。"),TEXT("Small dice often fall. I catch them in my net and hold them to my ear. I hear people talking.")},
            {TEXT("我在找父亲的声音。你要是有不想要的骰子，交给我听一听。"),TEXT("I'm looking for my father's voice. If you have a die you don't want, let me listen to it.")},
        },{
            {{TEXT("挑一颗骰子，放进他的网里"),TEXT("Put a die of yours in his net")},0,0,EGain::Remove,
             {TEXT("网眼轻轻晃动，等着你放手。给哪一颗、给不给，你说了算。"),TEXT("The mesh sways, waiting for you to let go. Which die, or whether at all, is up to you.")}},
            {{TEXT("收下压信的铜钱"),TEXT("Take the coin that weighs the letter down")},0,20,EGain::None,
             {TEXT("铜钱下面刻着一艘战船。你收好钱，把信钉回原处。"),TEXT("A warship is stamped under it. You pocket it and nail the letter back up.")}},
        }},
        // 3
        {{TEXT("一只手的船工"),TEXT("The One-Handed Boatman")},EPage::Prose,ESite::Mooring,{
            {TEXT("码头边坐着一个老船工，右胳膊从手肘往下是空的。"),TEXT("An old boatman sits by the dock. His right arm ends below the elbow.")},
            {TEXT("他说，年轻时和人抢一条船，他打出去一拳。"),TEXT("When he was young, he says, he fought a man over a boat and threw one punch.")},
            {TEXT("拳头还没碰到人，手和小臂就化成水，飞上天去。"),TEXT("Before it even landed, his hand and forearm turned to water and flew into the sky.")},
            {TEXT("后来他学会用左手包扎伤口，收钱给过路人治伤。"),TEXT("Later he learned to dress wounds left-handed. He charges travelers for it.")},
            {TEXT("他身后有条旧船陷在泥里，他一个人拖不动。"),TEXT("Behind him an old boat is stuck in the mud. He can't drag it out alone.")},
        },{
            {{TEXT("付钱请他包扎"),TEXT("Pay him to dress your wounds")},16,-15,EGain::None,
             {TEXT("他用牙咬住布头，左手一绕，伤口就扎得又紧又稳。"),TEXT("He holds the cloth in his teeth and winds with his left hand, tight and neat.")}},
            {{TEXT("帮他把旧船拖上岸"),TEXT("Help him drag the boat ashore")},-5,0,EGain::Dice,
             {TEXT("缆绳勒破你的手。船底卡着几颗天上掉下来的小骰子，你挑一颗。"),TEXT("The rope cuts your hands. A few fallen small dice are stuck under the hull. You take one.")}},
            {{TEXT("离开"),TEXT("Leave")},0,0,EGain::None,
             {TEXT("他朝你举了举左手，继续看他的船。"),TEXT("He raises his left hand to you and goes back to watching his boat.")}},
        }},
        // 4
        {{TEXT("柜台当班记录"),TEXT("The Counter Logbook")},EPage::Log,ESite::Pawnshop,{
            {TEXT("墓园门口的柜台没人看，上面摊着一本当班记录。"),TEXT("No one minds the counter at the graveyard gate. A duty logbook lies open on it.")},
            {TEXT("一号。寡妇来查丈夫在哪颗骰子里，掌柜收走她十年寿命。"),TEXT("No. 1. A widow asked which die held her husband. The clerk took ten years of her life.")},
            {TEXT("二号。一个汉子跟掌柜赌影子，输掉。掌柜把影子卷起来塞进抽屉。"),TEXT("No. 2. A man played the clerk for his shadow and lost. The clerk rolled it up and shut it in a drawer.")},
            {TEXT("三号。那汉子夜里冻死在门口。天上的骰子没动，掌柜照常开门。"),TEXT("No. 3. The man froze to death at the gate that night. The die in the sky didn't move. The counter opened as usual.")},
            {TEXT("四号这一行只写着日期。记录旁边放着一串抽屉钥匙。"),TEXT("No. 4 has only a date. A ring of drawer keys lies beside the book.")},
        },{
            {{TEXT("在记录上签名，换钥匙开抽屉"),TEXT("Sign the book and use a key on a drawer")},-8,0,EGain::Gear,
             {TEXT("名字写下去，你的头发白了几根。抽屉里是一件别人押下的旧物。"),TEXT("As you write your name, some hairs turn white. In the drawer is something someone staked.")}},
            {{TEXT("拿走柜台上没收起来的钱"),TEXT("Take the money left on the counter")},0,28,EGain::None,
             {TEXT("你把钱扫进口袋。抽屉里有东西在动，你没有打开。"),TEXT("You sweep it into your pocket. Something stirs in a drawer. You leave it shut.")}},
        }},
        // 5
        {{TEXT("印名单的老人"),TEXT("The Man Who Prints Names")},EPage::Prose,ESite::Calendar,{
            {TEXT("墓园的印字房里，一个老人正在印死去士兵的名单。"),TEXT("In the graveyard's print room, an old man is printing the names of dead soldiers.")},
            {TEXT("一万人全化进天上的骰子，墓里空着，家人只能找名字。"),TEXT("Ten thousand men melted into the die in the sky. The graves are empty, so families can only look for names.")},
            {TEXT("老人跟抄命人赌过一局，赌注是他的年月。他输了。"),TEXT("The old man once played dice with the Fate Scribe, staked his years, and lost.")},
            {TEXT("现在他每印错一个名字，就老一年。抄命人从没碰过他。"),TEXT("Now each name he misprints ages him a year. The Fate Scribe never touched him.")},
            {TEXT("他说，把小骰子在印版上滚一圈，里面那个人的名字就印出来。"),TEXT("Roll a small die across the plate, he says, and the name of the person inside prints itself.")},
        },{
            {{TEXT("挑一颗骰子，交给他印名字"),TEXT("Give him a die to print its name")},0,0,EGain::Remove,
             {TEXT("老人擦干净印版等着。交哪一颗由你定，改主意也行。"),TEXT("He wipes the plate and waits. You choose which die, and you can still change your mind.")}},
            {{TEXT("坐在印机旁歇一会儿"),TEXT("Rest beside the press")},10,0,EGain::None,
             {TEXT("他慢慢摇着印机，一个字也没有印错。你睡了一觉。"),TEXT("He cranks slowly and gets every name right. You get some sleep.")}},
        }},
        // 6
        {{TEXT("议会的速记"),TEXT("The Council Records")},EPage::Log,ESite::Proofroom,{
            {TEXT("晾绳上夹着一排记录，是白塔议会的速记员写的。"),TEXT("A row of records hangs clipped to a line, written by the White Tower Council's note taker.")},
            {TEXT("议长说：隔着千里下咒，手没碰到人，不算动手。全体同意。"),TEXT("The speaker said: a curse cast from a thousand miles away touches no one, so it isn't fighting. All agreed.")},
            {TEXT("第一位法师念完咒，腿先化掉，上半身被吸进镜子里。"),TEXT("The first mage finished his curse. His legs melted, and the rest of him was sucked into a mirror.")},
            {TEXT("第二位念得很小声，也进了镜子。他现在还在里面敲玻璃。"),TEXT("The second one whispered his, and went into a mirror too. He's still in there, tapping on the glass.")},
            {TEXT("剩下的议员改掷骰子。他们赢走对手的房子和寿命，一个也没化。"),TEXT("The others switched to dice. They won their rivals' houses and years, and not one of them melted.")},
        },{
            {{TEXT("掰开铅字架后面的暗格"),TEXT("Pry open the panel behind the type rack")},-6,0,EGain::Dice,
             {TEXT("铁皮划破手指。暗格里有几颗小骰子，每颗都在低声念咒，你挑一颗。"),TEXT("The tin cuts your finger. Inside are small dice, each muttering a spell. You take one.")}},
            {{TEXT("把桌上的铅字拿去卖"),TEXT("Sell the metal type on the table")},0,28,EGain::None,
             {TEXT("铅字沉甸甸的，能换一笔钱。记录还夹在绳上。"),TEXT("The type is heavy and fetches good money. The records stay on the line.")}},
        }},
        // 7
        {{TEXT("卡在闸口的法师"),TEXT("The Mage at the Gate")},EPage::Prose,ESite::Turnstile,{
            {TEXT("一个只有上半身的法师趴在闸口上，下半身早就化掉。"),TEXT("A mage with no lower half is sprawled over a turnstile. The rest of him melted long ago.")},
            {TEXT("他当年对着远处的仇人念咒，以为隔得远就没事。"),TEXT("He cursed an enemy from far away and thought the distance would keep him safe.")},
            {TEXT("如今他靠掷骰子过活，专赢过路人的寿命，从没受过罚。"),TEXT("Now he lives by dice, winning years off travelers. He has never been punished for it.")},
            {TEXT("他指着两道闸口说，左边闸杆下压着东西，右边能歇脚。"),TEXT("He points to two gates. Something is pinned under the left bar, he says. The right side has a place to rest.")},
            {TEXT("大钟停在十点零八分，就是他化掉的那一刻。"),TEXT("The big clock stopped at eight minutes past ten, the moment he melted.")},
        },{
            {{TEXT("用力推开左边闸杆"),TEXT("Shove the left bar open")},-6,0,EGain::OwnDice,
             {TEXT("铁杆弹回来砸中肩膀。杆下掉出几颗小骰子，你挑一颗。"),TEXT("The iron bar snaps back into your shoulder. Small dice drop out from under it. You take one.")}},
            {{TEXT("走右边闸口，坐下歇脚"),TEXT("Take the right gate and rest")},12,0,EGain::None,
             {TEXT("你睡到伤口不再疼。法师趴在远处，一直盯着你的骰袋。"),TEXT("You sleep until your wounds stop hurting. The mage lies far off, staring at your dice bag.")}},
        }},
        // 8
        {{TEXT("巨弩发射记录"),TEXT("The Crossbow Log")},EPage::Log,ESite::Diver,{
            {TEXT("观测窗前扔着潜水头盔和铅鞋，旁边是一本发射记录。"),TEXT("A diving helmet and lead boots lie by the viewing window, next to a firing log.")},
            {TEXT("占星师说：造一架巨弩，把天上的骰子射下来。"),TEXT("The astrologers said: build a giant crossbow and shoot down the die in the sky.")},
            {TEXT("弩机绞紧，射手扣动扳机。箭还没离弦，一百个射手全化掉。"),TEXT("The string was wound tight. The archers pulled the trigger, and all hundred melted before the bolt left.")},
            {TEXT("他们顺着观测窗飘上天，一个接一个钻进骰子里。"),TEXT("They floated out past the window and slipped into the die one after another.")},
            {TEXT("最后一页写着：弩还指着天。我没扣扳机，所以还能写字。"),TEXT("The last page says: the crossbow still points up. I didn't pull the trigger, so I can still write.")},
        },{
            {{TEXT("撬开射手的工具箱"),TEXT("Pry open the archers' toolbox")},-8,0,EGain::Gear,
             {TEXT("箱盖猛地弹起，撞伤你的手腕。里面有一件射手用过的旧物。"),TEXT("The lid springs up and hits your wrist. Inside is something an archer once used.")}},
            {{TEXT("拆下头盔上的铜件"),TEXT("Strip the copper fittings off the helmet")},0,38,EGain::None,
             {TEXT("铜件很值钱。头盔的玻璃里映着天上那颗骰子。"),TEXT("The copper is worth good money. The die in the sky shows in the helmet's glass.")}},
        }},
        // 9
        {{TEXT("递箭的搬运工"),TEXT("The Porter")},EPage::Prose,ESite::Convoy,{
            {TEXT("货车停在轨道上，一个独臂的搬运工守着一车木箱。"),TEXT("A freight car sits on the rails. A one-armed porter guards its wooden crates.")},
            {TEXT("射巨弩那天，他只是给射手递过一支箭。"),TEXT("The day they fired the crossbow, all he did was hand an archer a bolt.")},
            {TEXT("递箭的那条胳膊当场化掉，飞上天去。"),TEXT("The arm that passed it melted right then and flew into the sky.")},
            {TEXT("如今他到处收小骰子，想把当年的射手一个个找回来。"),TEXT("Now he collects small dice, hoping to find those archers one by one.")},
            {TEXT("箱子按射手编号排着，缺着十七号。他说十七号是他弟弟。"),TEXT("The crates are numbered by archer. Number seventeen is missing. That one, he says, is his brother.")},
        },{
            {{TEXT("在车厢灯下睡一觉"),TEXT("Sleep under the lamp in the car")},14,0,EGain::None,
             {TEXT("你醒来时天色没变，他还在一箱一箱地听。"),TEXT("When you wake, the sky hasn't changed, and he's still listening, crate by crate.")}},
            {{TEXT("挑一颗骰子，让他听听"),TEXT("Pick a die for him to listen to")},0,0,EGain::Remove,
             {TEXT("他把空箱推到你脚边。放不放、放哪一颗，由你决定。"),TEXT("He slides an empty crate to your feet. Whether to put one in, and which, is your call.")}},
        }},
        // 10
        {{TEXT("坐在椅子上的影子"),TEXT("The Shadow in the Chair")},EPage::Prose,ESite::Cutout,{
            {TEXT("纸屏后面有一把椅子，椅子上坐着一道没有身体的影子。"),TEXT("Behind a paper screen stands a chair. In it sits a shadow with no body.")},
            {TEXT("影子说，他带刀闯进神的大殿，刀刚抽出来，身子就化掉。"),TEXT("The shadow says he broke into the hall of the gods with a knife and melted the moment he drew it.")},
            {TEXT("他看清过殿上的情形：规则是三位神一起立下的。"),TEXT("He did see the hall: three gods made the rule together.")},
            {TEXT("他只朝其中一位拔刀，另外两位连头也没抬。"),TEXT("He drew on only one of them. The other two didn't even look up.")},
            {TEXT("影子的脚下压着几颗小骰子，发出细小的磕碰声。"),TEXT("A few small dice lie under the shadow's feet, clicking softly against each other.")},
        },{
            {{TEXT("在椅子边坐下，听他说完"),TEXT("Sit by the chair and hear him out")},12,0,EGain::None,
             {TEXT("他讲大殿里有六把椅子。讲到天黑，你的伤好了大半。"),TEXT("He tells you the hall holds six chairs. By nightfall most of your wounds have closed.")}},
            {{TEXT("掀起影子，拿下面的骰子"),TEXT("Lift the shadow and take the dice")},-8,0,EGain::OwnDice,
             {TEXT("影子冰得像铁，冻伤你的手指。骰子是同他闯殿的伙伴，你挑一颗。"),TEXT("The shadow is cold as iron and freezes your fingers. The dice hold his raiders. You take one.")}},
        }},
        // 11
        {{TEXT("闯殿人的信"),TEXT("A Raider's Letter")},EPage::Letter,ESite::Paperer,{
            {TEXT("墙纸上贴着一封信，字写得很大。"),TEXT("A letter is stuck to the wallpaper, written in large letters.")},
            {TEXT("往上走的人：我掷赢过一位神，天上的骰子裂开一道缝。"),TEXT("To whoever climbs: I out-rolled one god, and a crack opened in the die in the sky.")},
            {TEXT("我以为规则从此作废。可另外两位还坐着，谁动手照样融化。"),TEXT("I thought the rule was finished. But two gods stayed seated, and anyone who fought still melted.")},
            {TEXT("我跟第二位赌输，在灰港醒来，押上的东西全没了。"),TEXT("I lost to the second one and woke in Ash Harbor with nothing I had staked.")},
            {TEXT("我不打算再上去。梯子顶上的包袱，谁爬得动就拿走。"),TEXT("I'm not going up again. There's a bundle on top of the ladder. If you can climb, it's yours.")},
        },{
            {{TEXT("爬上梯子取包袱"),TEXT("Climb the ladder for the bundle")},-8,0,EGain::Gear,
             {TEXT("梯子断了一级，你重重摔下来。包袱还攥在手里，里面是一件旧物。"),TEXT("A rung snaps and you fall hard. The bundle is still in your hand, with an old item inside.")}},
            {{TEXT("刮下门上的金箔"),TEXT("Scrape the gold leaf off the door")},0,38,EGain::None,
             {TEXT("金箔能换不少钱。那封信你留在墙上。"),TEXT("The gold leaf is worth a lot. You leave the letter on the wall.")}},
        }},
        // 12
        {{TEXT("女儿拿起刀"),TEXT("She Picked Up a Knife")},EPage::Prose,ESite::Sweeper,{
            {TEXT("那天士兵冲进神殿，要抢最后一盆圣火。"),TEXT("That day soldiers burst into the temple to seize the last holy fire.")},
            {TEXT("我是守火的祭司，我知道动手会怎样，所以站着没动。"),TEXT("I was the fire's priest. I knew what fighting would do, so I didn't move.")},
            {TEXT("我女儿七岁，她捡起地上的刀，挡在我和士兵中间。"),TEXT("My daughter was seven. She took a knife off the floor and stood between me and the soldiers.")},
            {TEXT("刀刚举起来，她的手就开始往下滴，像蜡一样。"),TEXT("She had barely raised it when her hands began to drip like candle wax.")},
            {TEXT("她回头叫我。我伸手去抱，只抱到她的衣服。"),TEXT("She looked back and called for me. I reached for her and caught only her clothes.")},
        },{
            {{TEXT("靠着提灯暖一暖手"),TEXT("Warm your hands at the lantern")},8,0,EGain::None,
             {TEXT("灯里的火很小。我把两只手拢在灯罩上，坐到不发抖为止。"),TEXT("The flame is small. I cup both hands around the glass and sit until I stop shaking.")}},
            {{TEXT("取一点火星，点进骰子里"),TEXT("Touch a spark to the dice")},-5,0,EGain::OwnDice,
             {TEXT("火星烫伤我的指头。几颗小骰子亮起来，我挑一颗带走。"),TEXT("The spark burns my fingers. A few small dice light up, and I take one with me.")}},
        }},
        // 13
        {{TEXT("守夜人带来的消息"),TEXT("The Watchman's News")},EPage::Prose,ESite::Watch,{
            {TEXT("一个守夜人拦住我借火。作为交换，他告诉我一件事。"),TEXT("A night watchman stops me to ask for a light. In return, he tells me something.")},
            {TEXT("天上的骰子会掉碎块，掉下来的就是小骰子。"),TEXT("Pieces break off the die in the sky. Those pieces are the small dice.")},
            {TEXT("天上的骰子里的人，可能跟着碎块落到地上。"),TEXT("Someone inside the die in the sky may have fallen to the ground in one of those pieces.")},
            {TEXT("他亲耳听过一颗骰子里有小女孩在哭。那颗后来被人赢走。"),TEXT("He once heard a little girl crying inside a die. Somebody later won it off him.")},
            {TEXT("从这天起，我每捡到一颗骰子，都先对它喊一声女儿。"),TEXT("From that day on, I call to my daughter every time I pick up a die.")},
        },{
            {{TEXT("分一点圣火给他"),TEXT("Share a little holy fire with him")},-8,0,EGain::Gear,
             {TEXT("提灯暗下去一截，我冷得打颤。他塞给我一件旧物当谢礼。"),TEXT("The lantern dims and I shiver with cold. He presses an old keepsake on me as thanks.")}},
            {{TEXT("卖给他一截蜡烛"),TEXT("Sell him a stub of candle")},0,20,EGain::None,
             {TEXT("他付过钱，告诉我赢走那颗骰子的人往上层去了。"),TEXT("He pays and tells me the one who won that die went up to a higher layer.")}},
        }},
        // 14
        {{TEXT("我要向神要什么"),TEXT("What I Will Ask For")},EPage::Prose,ESite::SunBeast,{
            {TEXT("我在一副巨大的兽骨旁边歇脚，想着见到神以后的事。"),TEXT("I rest beside a huge skeleton and think about what happens when I reach a god.")},
            {TEXT("神只给赢家一样东西。我要女儿回来。"),TEXT("A god gives the winner one thing. I want my daughter back.")},
            {TEXT("神能不能办到，我不知道。"),TEXT("I don't know if a god can do it.")},
            {TEXT("我也想过别的愿望，比如让那天重来。"),TEXT("I've thought of other wishes, like living that day over.")},
            {TEXT("可我只能要一样东西，那就是她。"),TEXT("But I only get one thing, and that is her.")},
            {TEXT("她回来以后，我要告诉她，那天该挡在前面的人是我。"),TEXT("When she's back, I'll tell her I was the one who should have stood in front.")},
        },{
            {{TEXT("在兽骨旁睡一会儿"),TEXT("Sleep a while beside the bones")},12,0,EGain::None,
             {TEXT("我梦见她拿不动那把刀。醒来时，火还亮着。"),TEXT("I dream the knife is too heavy for her to lift. When I wake, the fire is still lit.")}},
            {{TEXT("不睡，连夜赶路"),TEXT("Skip sleep and walk through the night")},-5,0,EGain::OwnDice,
             {TEXT("我在黑路上摔破膝盖。摔倒的地方有几颗小骰子，我挨个喊过再挑。"),TEXT("I split my knee in the dark. Small dice lie where I fell. I call to each one before I pick.")}},
        }},
        // 15
        {{TEXT("写给船员的信"),TEXT("A Letter to My Crew")},EPage::Letter,ESite::Mooring,{
            {TEXT("弟兄们：今晚我把那天的事写下来，念给你们听。"),TEXT("Crew: tonight I'm writing down what happened that day, and I'll read it to you.")},
            {TEXT("借时者在码头摆开骰桌，一局赢走你们所有人剩下的年月。"),TEXT("The Time Lender set up his table on the dock and won all your remaining years in one game.")},
            {TEXT("半夜我听见甲板上有人咳嗽，上去一看，大副头发全白。"),TEXT("At midnight I heard coughing on deck. I went up and found the first mate's hair gone white.")},
            {TEXT("天亮前，你们一个接一个老死。渡鸦从你们胸口飞出来。"),TEXT("Before dawn you died of old age, one by one. A raven flew out of each chest.")},
            {TEXT("我拔出刀要去找他，手指立刻开始融化，我只好把刀扔掉。"),TEXT("I drew my blade to go after him. My fingers started melting at once, so I threw it away.")},
        },{
            {{TEXT("把信念给渡鸦听"),TEXT("Read the letter to the ravens")},8,0,EGain::None,
             {TEXT("渡鸦安静地站了一排。我念完，在它们中间睡着。"),TEXT("The ravens stand quietly in a row. I finish reading and fall asleep among them.")}},
            {{TEXT("拿大副的怀表换钱"),TEXT("Sell the first mate's pocket watch")},0,15,EGain::None,
             {TEXT("码头的人肯收。表早就停在那天夜里。"),TEXT("A man on the dock buys it. It stopped that night.")}},
        }},
        // 16
        {{TEXT("老水手说的事"),TEXT("What the Old Sailor Said")},EPage::Letter,ESite::Netter,{
            {TEXT("弟兄们：我在晾网场遇到一个老水手，他认得借时者。"),TEXT("Crew: at the net yard I met an old sailor who knows the Time Lender.")},
            {TEXT("他说，借时者几千年没输过，偏偏从不靠近神的大殿。"),TEXT("He says the Time Lender hasn't lost in thousands of years, yet he never goes near the hall of the gods.")},
            {TEXT("凡是要上去找神的人，借时者都出年月雇人拦路。"),TEXT("Whenever anyone heads up to find a god, the Time Lender pays years to have them stopped.")},
            {TEXT("他怕有人赢下神，改掉规则。规则一没，他挨一刀就会死。"),TEXT("He's afraid someone will beat a god and change the rule. Without it, one stab would kill him.")},
            {TEXT("所以我走的路没有错。你们也听见了，跟我走。"),TEXT("So my course is right. You heard it too. Come with me.")},
        },{
            {{TEXT("顶着逆流连夜赶路"),TEXT("Sail against the current all night")},-5,0,EGain::OwnDice,
             {TEXT("浪把我拍在甲板上。渔网里捞上几颗小骰子，我挑一颗。"),TEXT("A wave slams me onto the deck. The net hauls up a few small dice, and I take one.")}},
            {{TEXT("放下一颗骰子，轻装上路"),TEXT("Put a die down and travel light")},0,0,EGain::Remove,
             {TEXT("我停下船，把骰袋摊开。放下哪一颗，还得再想想。"),TEXT("I stop the boat and open my dice bag. I need to think about which one to leave.")}},
            {{TEXT("记下他的话，先靠岸"),TEXT("Write down his words and head ashore")},0,0,EGain::None,
             {TEXT("我把这封信叠好，塞进大副的怀表盒。"),TEXT("I fold the letter and tuck it into the first mate's watch case.")}},
        }},
        // 17
        {{TEXT("赢下神以后"),TEXT("After I Beat a God")},EPage::Letter,ESite::Mooring,{
            {TEXT("弟兄们：要是我赢下神，我只要一样东西。"),TEXT("Crew: if I beat a god, there's only one thing I want.")},
            {TEXT("废掉那条规则，让人可以动手。"),TEXT("End that rule, so people can fight again.")},
            {TEXT("然后我带上刀去找借时者，亲手杀掉他。"),TEXT("Then I'll take a knife, find the Time Lender, and kill him with my own hand.")},
            {TEXT("规则废掉以后天下会变成什么样，我不知道。"),TEXT("I don't know what the world will be like once the rule is gone.")},
            {TEXT("你们要是不想让我去，就飞走一只给我看。"),TEXT("If you don't want me to go, have one of you fly away so I can see.")},
            {TEXT("没有一只飞走。"),TEXT("Not one of them flies off.")},
        },{
            {{TEXT("跟渡鸦坐到天亮"),TEXT("Sit up with the ravens until dawn")},12,0,EGain::None,
             {TEXT("渡鸦挤在我肩上和腿上。我靠着桅杆睡到天亮。"),TEXT("They crowd my shoulders and legs. I lean on the mast and sleep till morning.")}},
            {{TEXT("现在就起锚"),TEXT("Weigh anchor now")},-5,0,EGain::OwnDice,
             {TEXT("缆绳磨破我的手掌。舱底翻出几颗旧小骰子，我挑一颗。"),TEXT("The anchor rope tears my palm. I dig a few old small dice out of the hold and take one.")}},
        }},
        // 18
        {{TEXT("那张照片"),TEXT("The Photograph")},EPage::Log,ESite::Proofroom,{
            {TEXT("一。傍晚，我在屋顶试相机，对着天上按下快门。"),TEXT("One. At dusk I was testing my camera on the roof, and I took a shot of the sky.")},
            {TEXT("二。照片在药水里显出来。天上干干净净，没有骰子。"),TEXT("Two. The picture came up in the tray. The sky was clear. There was no die.")},
            {TEXT("三。照片里有个人站在神面前说话。她穿着我的外套。"),TEXT("Three. Someone in the picture stood before a god, talking. She wore my coat.")},
            {TEXT("四。她左手有一道疤，跟我的一样。那就是我。"),TEXT("Four. She had a scar on her left hand, the same as mine. She was me.")},
            {TEXT("五。我把脑子翻遍，一点也想不起这件事。"),TEXT("Five. I've searched my head, and I can't remember any of it.")},
        },{
            {{TEXT("凑近红灯再看一遍"),TEXT("Look again, close to the red lamp")},-5,0,EGain::OwnDice,
             {TEXT("药水蛰伤我的手。照片旁有几颗小骰子，我挑一颗带上。"),TEXT("The chemicals sting my hand. Small dice lie beside the photo, and I take one.")}},
            {{TEXT("卖掉多出来的相纸"),TEXT("Sell the spare photo paper")},0,15,EGain::None,
             {TEXT("相纸换来一些钱。那张照片我贴身收着。"),TEXT("The paper brings in some money. I keep the photo on me.")}},
        }},
        // 19
        {{TEXT("照片里的六把椅子"),TEXT("Six Chairs")},EPage::Prose,ESite::Proofroom,{
            {TEXT("我找到一间旧暗房，把照片放大洗了一遍。"),TEXT("I found an old darkroom and printed the photo again, much larger.")},
            {TEXT("神的身后摆着椅子，一共六把。"),TEXT("Behind the god there were chairs. Six of them.")},
            {TEXT("路上听人说过，六把椅子只在神的大殿里有。"),TEXT("I've heard on the road that six chairs stand only in the hall of the gods.")},
            {TEXT("这么说照片拍的是真事。我进过神的大殿，还活着走出来。"),TEXT("So the photo is real. I've been in that hall, and I walked out alive.")},
            {TEXT("我到底说过什么，照片拍不出声音，只能当面去问。"),TEXT("A picture can't record what I said. I'll have to ask face to face.")},
        },{
            {{TEXT("撬开暗房里锁着的柜子"),TEXT("Force the locked cabinet in the darkroom")},-8,0,EGain::Gear,
             {TEXT("柜门的玻璃划伤我的手。里面是前一个摄影师留下的旧物。"),TEXT("The glass door cuts my hand. Inside is an old item left by the photographer before me.")}},
            {{TEXT("关上红灯，坐一会儿"),TEXT("Switch off the red lamp and sit a while")},8,0,EGain::None,
             {TEXT("我在黑暗里坐了很久，手不再抖。"),TEXT("I sit in the dark a long time until my hands stop shaking.")}},
        }},
        // 20
        {{TEXT("我要问的话"),TEXT("My Question")},EPage::Prose,ESite::Cutout,{
            {TEXT("纸屏上映出我的影子，旁边是一把空椅子。"),TEXT("My shadow falls on the paper screen, next to an empty chair.")},
            {TEXT("赢下神以后，我要的东西只有一个答案。"),TEXT("When I beat a god, all I want is one answer.")},
            {TEXT("我会问：很久以前，我站在你面前说了什么？"),TEXT("I'll ask: long ago, when I stood in front of you, what did I say?")},
            {TEXT("神要是不肯讲，我就把赢来的那一样东西用在这句话上。"),TEXT("If the god won't tell me, I'll spend the one thing I've won on that.")},
            {TEXT("听完以后怎么办，我还没想好。"),TEXT("What I'll do after I hear it, I haven't decided.")},
        },{
            {{TEXT("对着空椅子练一遍问话"),TEXT("Practice the question on the empty chair")},12,0,EGain::None,
             {TEXT("问第三遍时，我的声音终于稳下来。"),TEXT("By the third try, my voice finally holds steady.")}},
            {{TEXT("不练了，直接赶路"),TEXT("Skip practice and get moving")},-5,0,EGain::OwnDice,
             {TEXT("我绊倒一把椅子，撞青膝盖。椅子下面散着几颗小骰子。"),TEXT("I trip over a chair and bruise my knee. A few small dice lie scattered under it.")}},
        }},
        // 21
        {{TEXT("缠布的铃"),TEXT("The Wrapped Bell")},EPage::Prose,ESite::Watch,{
            {TEXT("路边摆着一摊旧铃铛，摆摊的人耳朵听不见。"),TEXT("A man sells old bells by the road. He can't hear any of them.")},
            {TEXT("他从前给王庭擦钟。有天早上，他看见钟舌上缠着布。"),TEXT("He used to polish the bell of the Ember Court. One morning he found cloth wrapped around its tongue.")},
            {TEXT("他想把布解下来，有个士兵按住他的手，给了他半块银子。"),TEXT("He tried to take it off. A soldier held his hand down and gave him half a silver piece.")},
            {TEXT("那天钟响得很闷，也很晚。他从此听不见别的声音。"),TEXT("The bell rang late that day, and dull. He hasn't heard another sound since.")},
            {TEXT("摊上最小的一只铃，铃舌也缠着那种黑布。"),TEXT("The smallest bell on his stall has the same black cloth around its tongue.")},
        },{
            {{TEXT("替他把摊子推上坡，换那只铃"),TEXT("Push his cart uphill in exchange for the bell")},-6,0,EGain::Item,
             {TEXT("他用手摸着铃，等它停下来，才放进你手里。"),TEXT("He rests his hand on the bell until it is still, then gives it to you.")},0},
            {{TEXT("捡起滚到路边的铜钱"),TEXT("Pick up the coins that rolled off")},0,22,EGain::None,
             {TEXT("他背对着你数铃铛。你没有出声，他也听不见。"),TEXT("He is counting bells with his back to you. You say nothing, and he can't hear.")}},
        }},
        // 22
        {{TEXT("庆功会的账"),TEXT("The Victory Feast Bill")},EPage::Ledger,ESite::Calendar,{
            {TEXT("这是一本庆功会的账，那天庆祝的是世上再也没有仗打。"),TEXT("This is the bill for a feast. They were celebrating the end of all wars.")},
            {TEXT("请来的客人 | 四百位"),TEXT("Guests invited | 400")},
            {TEXT("用旧剑熔成的纪念章 | 四百枚"),TEXT("Medals cast from old swords | 400")},
            {TEXT("当晚掷骰子输掉房子的客人 | 三十一位"),TEXT("Guests who lost their homes at dice that night | 31")},
            {TEXT("账房在末尾写：第二天早上，街上睡着三十一户人家，没人动手，都守规矩。"),TEXT("The clerk wrote at the end: by morning, thirty-one families slept in the street. No one broke the rule.")},
        },{
            {{TEXT("撬开钉死的礼盒"),TEXT("Pry open the sealed gift box")},-5,0,EGain::Item,
             {TEXT("盒里是一枚没发出去的纪念章，背面还能摸到剑刃的棱。"),TEXT("Inside is a medal no one claimed. You can still feel the edge of a blade on its back.")},8},
            {{TEXT("喝掉账上没开的那瓶酒"),TEXT("Drink the bottle listed as unopened")},10,0,EGain::None,
             {TEXT("酒有点酸，喝下去手脚都热起来。"),TEXT("The wine has turned a little sour, but it warms your hands and feet.")}},
        }},
        // 23
        {{TEXT("捡骰人的规矩"),TEXT("The Dice Pickers' Rules")},EPage::Log,ESite::Netter,{
            {TEXT("棚子的柱子上钉着一张纸，是捡骰人定的规矩。"),TEXT("A sheet of paper is nailed to the post of a hut. It lists the dice pickers' rules.")},
            {TEXT("一。骰子刚落地时烫手，用网接，别用手。"),TEXT("One. Dice are hot when they land. Use a net, not your hands.")},
            {TEXT("二。捡到会哭的，当天就卖，不要带回家过夜。"),TEXT("Two. If you find one that cries, sell it the same day. Don't keep it at home overnight.")},
            {TEXT("三。叫得出你名字的，不许卖。"),TEXT("Three. If one knows your name, you may not sell it.")},
            {TEXT("第三条下面有人加了一行小字：我卖了，那是我弟弟。"),TEXT("Under rule three someone added in small letters: I sold it. It was my brother.")},
        },{
            {{TEXT("补好破网，带走它"),TEXT("Mend the torn net and take it")},-5,0,EGain::Item,
             {TEXT("网线割手。网底兜着一点热气，像刚接过东西。"),TEXT("The cord cuts your fingers. The bottom of the net is warm, as if it just caught something.")},27},
            {{TEXT("翻翻棚里卖剩的骰子"),TEXT("Look through the dice they couldn't sell")},-4,0,EGain::Dice,
             {TEXT("你把它们一颗颗贴到耳边，挑了一颗不说话的。"),TEXT("You hold each one to your ear and choose one that doesn't speak.")}},
        }},
        // 24
        {{TEXT("没有影子的小孩"),TEXT("The Child Without a Shadow")},EPage::Prose,ESite::Cutout,{
            {TEXT("一个小孩坐在路灯下，地上没有他的影子。"),TEXT("A child sits under a streetlamp. There is no shadow on the ground.")},
            {TEXT("他父亲输光了钱，拿儿子的影子抵了一晚上的赌本。"),TEXT("His father lost everything at dice and pawned the boy's shadow for one more night's stake.")},
            {TEXT("没有影子就留不住热气，他大夏天也裹着棉被。"),TEXT("Without a shadow you can't keep warm. He wears a quilt even in summer.")},
            {TEXT("当票他一直攥着，赎期早就过了。"),TEXT("He still holds the pawn ticket. The date on it passed long ago.")},
            {TEXT("他问你，收税官的箱子里黑不黑。"),TEXT("He asks you whether it's dark inside the Tax Collector's chest.")},
        },{
            {{TEXT("付钱买下当票，答应替他去找"),TEXT("Buy the ticket and promise to look for it")},0,-20,EGain::Item,
             {TEXT("他把票递给你，票投在地上的影子，是个小孩的样子。"),TEXT("He hands it over. The shadow it throws on the ground is shaped like a child.")},34},
            {{TEXT("坐在他旁边，把灯让给他"),TEXT("Sit with him and let him have the lamp")},8,0,EGain::None,
             {TEXT("你们挤在一床棉被下面。天亮前他睡着了。"),TEXT("You share the quilt. He falls asleep before dawn.")}},
        }},
        // 25
        {{TEXT("改了一个字"),TEXT("One Word Changed")},EPage::Letter,ESite::Proofroom,{
            {TEXT("桌上有封写给校对员的信，没有封口。"),TEXT("On the desk is a letter to the Proofreader. It was never sealed.")},
            {TEXT("先生，赌约上写的是借我母亲一天，我亲眼看着写的。"),TEXT("Sir, the wager said you would borrow my mother for one day. I watched it being written.")},
            {TEXT("第二天再看，一天变成了一年。字是您的，签名是我的。"),TEXT("The next morning, one day had become one year. The handwriting was yours. The signature was mine.")},
            {TEXT("她今年在您那儿擦了一年的铅字，回来时手指是黑的，洗不掉。"),TEXT("She spent the year cleaning your type. When she came home her fingers were black, and it won't wash off.")},
            {TEXT("我不求您改回来，只想问，您是用哪支笔改的。"),TEXT("I'm not asking you to change it back. I only want to know which pen you used.")},
        },{
            {{TEXT("从废纸堆里翻出那张赌约"),TEXT("Dig the wager out of the waste paper")},-6,0,EGain::Item,
             {TEXT("纸上“一天”的“天”字底下，还能看见刮过的毛边。"),TEXT("Under the word \"year\" you can still see where the paper was scraped.")},32},
            {{TEXT("拿走压信的铅块去卖"),TEXT("Take the lead paperweight and sell it")},0,26,EGain::None,
             {TEXT("铅块很沉。信没有东西压着，被风翻了一页。"),TEXT("It's heavy. With nothing to hold it down, the letter turns a page in the wind.")}},
        }},
        // 26
        {{TEXT("修表的人"),TEXT("The Watchmaker")},EPage::Prose,ESite::Turnstile,{
            {TEXT("一个修表匠守着一柜子怀表，每只都走得不一样快。"),TEXT("A watchmaker keeps a cabinet of pocket watches. No two of them run at the same speed.")},
            {TEXT("他说客人跟借时者赌过，输掉多少年，表就快多少。"),TEXT("He says their owners gambled with the Time Lender. The more years they lost, the faster their watches run.")},
            {TEXT("有只表一夜之间走完了六十二年，停在天亮的时候。"),TEXT("One watch ran through sixty-two years in a single night and stopped at dawn.")},
            {TEXT("送表来的是个女船长，她没取走，付的钱也没要找。"),TEXT("A ship's captain brought it in. She never came back for it, or for her change.")},
        },{
            {{TEXT("帮他擦完一柜子表，换那只停掉的"),TEXT("Clean the whole cabinet in exchange for the stopped one")},-6,0,EGain::Item,
             {TEXT("表盖里夹着一根黑羽毛。他说那不是他放的。"),TEXT("There is a black feather inside the lid. He says he didn't put it there.")},25},
            {{TEXT("在柜台后面睡一会儿"),TEXT("Sleep behind the counter for a while")},12,0,EGain::None,
             {TEXT("满屋都是滴答声。你醒来时，外面还是同一个傍晚。"),TEXT("The room is full of ticking. When you wake, it is still the same evening outside.")}},
        }},
        // 27
        {{TEXT("给神修椅子"),TEXT("Chairs for the Gods")},EPage::Prose,ESite::Paperer,{
            {TEXT("一个木匠在走廊里刨木头，他给神殿修了三十年椅子。"),TEXT("A carpenter is planing wood in the corridor. He has mended the chairs of the gods' hall for thirty years.")},
            {TEXT("他说六把椅子总有一把会坏，断的都是同一条腿。"),TEXT("He says one of the six chairs keeps breaking, always at the same leg.")},
            {TEXT("坐在上面的那位没有身体，可椅子一年比一年沉。"),TEXT("The one who sits there has no body, yet the chair gets heavier every year.")},
            {TEXT("去年他趴下去看，椅子底下的影子有两个人。"),TEXT("Last year he got down on the floor to look. Under that chair were the shadows of two people.")},
            {TEXT("他把换下来的椅脚留着，不敢拿去烧火。"),TEXT("He keeps the broken legs. He doesn't dare burn them.")},
        },{
            {{TEXT("帮他把新椅子抬进去"),TEXT("Help him carry the new chair in")},-8,0,EGain::Item,
             {TEXT("椅子很重，抬它的却只有你们两个。他塞给你一截旧椅脚。"),TEXT("It is very heavy for two people. He presses an old chair leg into your hands.")},40},
            {{TEXT("收下他分你的工钱"),TEXT("Take a share of his wages")},0,32,EGain::None,
             {TEXT("他说神殿付钱从不拖欠，只是硬币上没有人头。"),TEXT("He says the gods always pay on time, but there is no face on the coins.")}},
        }},
        // 28
        {{TEXT("往上漏的盐"),TEXT("Salt That Falls Upward")},EPage::Prose,ESite::Convoy,{
            {TEXT("车厢里堆着盐袋，袋口朝下，盐粒一颗颗往上掉。"),TEXT("The car is stacked with sacks of salt, hung upside down. The grains fall upward, one by one.")},
            {TEXT("卖盐的女人说，这是逆流之海晒出来的盐，扎不紧就会飞走。"),TEXT("The woman selling it says it comes from the Backward Sea. Tie it loosely and it flies away.")},
            {TEXT("她丈夫在当年那条船上当厨子，没开过炮，也没拿过刀。"),TEXT("Her husband was a cook on one of those ships. He never fired a cannon or held a blade.")},
            {TEXT("船被吸上去的时候，他正在往汤里放盐。"),TEXT("When the ship was pulled up, he was salting the soup.")},
            {TEXT("她每年往天上放一袋，说他做菜口重。"),TEXT("Every year she lets one sack go. He likes his food salty, she says.")},
        },{
            {{TEXT("帮她扎紧所有的袋子，换一袋"),TEXT("Tie up every sack for her and take one")},-6,0,EGain::Item,
             {TEXT("袋子在你手里轻轻往上拽，像有人在另一头拉。"),TEXT("The bag tugs upward in your hand, as if someone were pulling from the other end.")},21},
            {{TEXT("跟她一起喝碗汤"),TEXT("Share a bowl of soup with her")},12,0,EGain::None,
             {TEXT("汤很咸。她看着你喝完，又给你添了半碗。"),TEXT("It's very salty. She watches you finish it and gives you half a bowl more.")}},
        }},
        // 29
        {{TEXT("没送到的军令"),TEXT("The Undelivered Order")},EPage::Letter,ESite::Sweeper,{
            {TEXT("一个信差坐在台阶上，包里只剩一封信，火漆没拆。"),TEXT("A messenger sits on the steps with one letter left in his bag. The wax seal is unbroken.")},
            {TEXT("信是国王写给抢火军队的，他在路上被雨耽误了半天。"),TEXT("The king wrote it to the army sent for the holy fire. Rain held the messenger up for half a day.")},
            {TEXT("等他赶到，地上只有空盔甲，没有人能收信。"),TEXT("When he got there, only empty armor was left. There was no one to take it.")},
            {TEXT("他一直没敢拆。他怕上面写的是撤回来。"),TEXT("He has never dared to open it. He is afraid it says to turn back.")},
            {TEXT("信封对着光，能看见里面只有两个字。"),TEXT("Hold the envelope up to the light and you can see there are only two words inside.")},
        },{
            {{TEXT("替他背完剩下的路，接过这封信"),TEXT("Carry his bag the rest of the way and take the letter")},-8,0,EGain::Item,
             {TEXT("他松开手，肩膀跟着塌下去。你没有拆，他也没有问。"),TEXT("He lets go, and his shoulders drop. You don't open it, and he doesn't ask.")},18},
            {{TEXT("把干粮分他一半，一起坐会儿"),TEXT("Share your food and sit with him")},10,0,EGain::None,
             {TEXT("他吃得很慢，每吃一口就看一眼来时的路。"),TEXT("He eats slowly. After every bite he looks back at the road he came by.")}},
        }},
    };
    static_assert(UE_ARRAY_COUNT(Pages)==TaleCount);
    check(Id>=0 && Id<TaleCount);
    return Pages[Id];
}

const TCHAR* Reconcile(int32 Side,int32 Records,int32 Pages)
{
    static const Story::FLine Lines[]={
        {TEXT("国王抢圣火，整支军队融进骰子，成为它的第一面。"),TEXT("The king grabbed for the holy fire, and his army melted into the die to become its first side.")},
        {TEXT("两支舰队开炮，连船带海被吸上去，成为骰子的第二面。"),TEXT("Two fleets opened fire, were pulled up with the sea, and became the second side of the die.")},
        {TEXT("一万人开战，一具尸体也没留下，成为骰子的第三面。"),TEXT("Ten thousand went to war, left no bodies, and became the third side of the die.")},
        {TEXT("法师下咒害人，半个身子卡进塔里的镜子，成为骰子的第四面。"),TEXT("The mages cursed to harm, got stuck halfway in the tower's mirrors, and became the die's fourth side.")},
        {TEXT("射手向骰子放箭，自己先融进去，成为骰子的第五面。"),TEXT("The archers shot at the die, melted into it first, and became its fifth side.")},
        {TEXT("一队刺客向神拔刀，只剩下影子，成为骰子的第六面。"),TEXT("The raiders drew on the gods, left only shadows, and became the sixth side of the die.")},
    };
    static_assert(UE_ARRAY_COUNT(Lines)==6);
    if(Side<0 || Side>=6 || !(Records&(1<<Side))) return TEXT("");
    return ((Pages>>(2*Side))&3)==3?Story::Say(Lines[Side]):TEXT("");
}

FString TaleDelta(int32 HP,int32 Gold)
{
    FString Text;
    if(Gold) Text=FString::Printf(TEXT("金币 %+d"),Gold);
    if(HP){
        if(Gold) Text+=TEXT("，");
        Text+=FString::Printf(TEXT("生命 %+d"),HP);
    }
    return Text;
}

FString ChoiceRule(const FTaleChoice& Choice)
{
    FString Text=TaleDelta(Choice.HP,Choice.Gold);
    const TCHAR* Reward=TEXT("");
    switch(Choice.Gain){
    case EGain::Dice: Reward=TEXT("通用骰三选一，可跳过"); break;
    case EGain::OwnDice: Reward=TEXT("当前角色专属骰三选一，可跳过"); break;
    case EGain::Gear: Reward=TEXT("获得 1 件装备"); break;
    case EGain::Item: break;
    case EGain::Remove: Reward=TEXT("免费移除 1 颗骰子，可跳过"); break;
    case EGain::None: break;
    }
    // A named piece, or the one standing in for it, is written out.
    const FString Gift=Choice.Piece>=0?FString(TEXT("获得 "))+FFloorGear::Name(Choice.Piece):FString(Reward);
    if(!Gift.IsEmpty() && !Text.IsEmpty()) Text+=TEXT("，");
    Text+=Gift;
    if(Text.IsEmpty()) Text=TEXT("无");
    return Text;
}

namespace TaleBook
{
    FString Path(bool FloorCheck)
    {
        if(FloorCheck) return {};
        return FPaths::ProjectSavedDir()/TEXT("Pages.txt");
    }

    int32 Read(const FString& File)
    {
        if(File.IsEmpty()) return 0;
        const int64 Size=IFileManager::Get().FileSize(*File);
        if(Size<=0 || Size>64) return 0;
        TArray<uint8> Bytes;
        if(!FFileHelper::LoadFileToArray(Bytes,*File) || Bytes.Num()!=Size) return 0;
        int32 Start=Size>=3 && Bytes[0]==0xef && Bytes[1]==0xbb && Bytes[2]==0xbf?3:0;
        int32 End=Bytes.Num();
        while(End>Start && (Bytes[End-1]==10 || Bytes[End-1]==13)) --End;
        int64 Bits=0;
        for(int32 I=Start;I<End;++I){
            if(Bytes[I]<'0' || Bytes[I]>'9') return 0;
            Bits=Bits*10+Bytes[I]-'0';
            if(Bits>TaleMask) return 0; // bound the accumulator before the next multiply
        }
        return int32(Bits);
    }

    bool Merge(const FString& File,int32 Pages)
    {
        if(File.IsEmpty() || (Pages&~TaleMask)) return false;
        const FString Temp=File+TEXT(".tmp");
        const int32 Bits=Read(File)|Pages;
        if(!FFileHelper::SaveStringToFile(FString::FromInt(Bits),*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
            || Read(Temp)!=Bits || !RunFile::Replace(Temp,File)){
            IFileManager::Get().Delete(*Temp,false);
            return false;
        }
        return true;
    }
}
}
