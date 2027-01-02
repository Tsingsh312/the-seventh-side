#include "StoryText.h"
#include "FloorPlay.h"

namespace DiceTable
{
FStageShot FStageShot::Make(EShot Kind,TArray<FString> Words)
{
    FStageShot Out;
    Out.Kind=Kind;
    Out.Lines=MoveTemp(Words);
    // Action is the earliest the camera may leave: the prop has finished moving.
    switch(Kind){
    case EShot::Entrance:Out.Action=1.96f;Out.Tail=1.38f;break;
    case EShot::Half:Out.Action=1.6f;break;
    case EShot::World:case EShot::Ending:Out.Action=6.5f;break;
    case EShot::Fall:Out.Lead=.68f;Out.Action=2.48f;Out.Tail=.68f;break;
    case EShot::Chapter:Out.Lead=.3f;Out.Tail=.4f;break;
    default:break;
    }
    return Out;
}

float FStageShot::Planned() const
{
    float Words=Lead;
    for(const auto& L:Lines) Words+=Story::Seconds(L);
    return FMath::Max(Words,Action)+Tail;
}

void FStageShot::Advance(float Dt,bool Press,bool Skip)
{
    bPressed|=Press || Skip;
    if(Skip){
        Line=Lines.Num();
        Age=FMath::Max(Age,Planned());
        Out=Age-Tail;
        return;
    }
    if(Press){
        // A press turns the sentence. With none left it hurries the move.
        // Before the first one shows it does nothing, so the camera never jumps.
        if(Speaking()){++Line;LineAge=0;}
        else if(Line>=Lines.Num()) bHurry=true;
    }
    const float Step=Dt*(bHurry?5.f:1.f);
    const float Before=Age;
    Age+=Step;
    if(Speaking()){
        LineAge+=FMath::Min(Step,Age-FMath::Max(Before,Lead));
        if(LineAge>=Story::Seconds(Lines[Line])){++Line;LineAge=0;}
    }
    if(Out<0 && Line>=Lines.Num() && Age>=Action) Out=Age;
}

namespace Story
{
static_assert(FFloorHeroes::HeroCount==3);
static bool bInEnglish=false;
void SetEnglish(bool bEnglish){bInEnglish=bEnglish;}
const TCHAR* Say(const FLine& Line)
{
    if(bInEnglish && Line.En && *Line.En) return Line.En;
    return Line.Zh?Line.Zh:TEXT("");
}
#define BOTH(Zh,En) {TEXT(Zh),TEXT(En)}
// Generated from Docs/features/production/script.md. A sentence list ends at
// the first empty pair. ScriptTests compares every line against that file.
static constexpr FLine World[MaxSentences]={
    BOTH("这个世界不允许战斗。这是神定下的规则。","Fighting is forbidden in this world. A god made that rule."),
    BOTH("天上倒悬着一颗巨大的骰子。谁敢动手伤人，身体就会融化，被吸上天，变成骰子的一部分。","A giant die hangs upside down in the sky. If you try to hurt someone, your body melts, rises up, and becomes part of it."),
    BOTH("曾经有六支军队不信。现在，骰子的六个面就是他们。","Six armies did not believe it. Now they are the six sides of the die."),
    BOTH("从那以后，所有争端都在骰桌上解决。赌注可以是钱，是寿命，也可以是影子。","Since then, every dispute is settled at the dice table. You can stake your money, your years, or even your shadow."),
    BOTH("谁能一路赢到神的面前，再赢下神，就能向神要一样东西。","Win your way to a god, beat that god, and you may ask for one thing.")
};
// Copied from Docs/features/unlocks/design.md section 5, in chapter order.
static constexpr FLine Chapters[FChapters::Count][MaxSentences]={
    // 祭司一
    {BOTH("我在灰港的长凳上，把捡来的小骰子一颗颗摆开。","On a bench in Ash Harbor, I lined up the small dice I had picked up."),
     BOTH("每一颗我都喊女儿的小名，没有一颗应我。","I called my daughter's pet name to each one. None of them answered."),
     BOTH("有颗烧黑的骰子开口，说他是当年来抢圣火的士兵。","A burnt one spoke. He was one of the soldiers who came for the holy fire."),
     BOTH("他说那天他也融掉了，往天上升的时候，看见旁边有个小女孩。","He melted that day too. On the way up, he saw a little girl beside him."),
     BOTH("她手里还攥着那把刀。","She was still holding the knife.")},
    // 祭司二
    {BOTH("收骰子的老太婆把提灯举起来，问我火还剩多少。","The old woman who collects dice lifted my lantern and asked how much fire was left."),
     BOTH("我说只剩一指高。","I said it was down to the height of one finger."),
     BOTH("她说王庭的圣火能照出骰子里的人，照一颗，就短一截。","She said the holy fire can show who is inside a die. Each look burns some of it away."),
     BOTH("我照了三颗，里面是一个铁匠、一个哨兵、一个奶妈。","I looked into three. A blacksmith, a sentry and a nurse."),
     BOTH("剩下的火我留着，留给她那一颗。","I'm saving the rest for the die she is in.")},
    // 祭司三
    {BOTH("骰子裂缝里掉下一根红头绳，落在我脚边。","A red hair tie fell out of the crack in the die and landed at my feet."),
     BOTH("那是我早上给她扎的，结打得很难看。","I tied it in her hair that morning. It was a clumsy knot."),
     BOTH("我对着缝喊她，里面有很多人一起喊。","I called to her through the crack. Many voices called back at once."),
     BOTH("我听不出哪一个是她。","I couldn't tell which one was hers.")},
    // 船长一
    {BOTH("我回灰港数渡鸦，一共四十一只，一只没少。","Back in Ash Harbor I counted the ravens. Forty-one. None missing."),
     BOTH("有只渡鸦叼来一颗湿骰子，放在我手心。","One of them dropped a wet die into my palm."),
     BOTH("里面是逆流之海的炮手，开炮那天，他连人带船升上了天。","A gunner from the Backward Sea was inside. The day he fired, he went up with his ship."),
     BOTH("他说上头没有水，可耳边一直有浪声。","He says there is no water up there, but he never stops hearing waves.")},
    // 船长二
    {BOTH("我在借时者的账本上找到我那艘船。","I found my ship in the Time Lender's ledger."),
     BOTH("四十一个名字，每个后面写着还剩多少年，全划掉了。","Forty-one names, each with the years they had left, all crossed out."),
     BOTH("最小的是我的见习水手，十四岁，剩六十二年。","The youngest was my cabin boy. He was fourteen, with sixty-two years to go."),
     BOTH("最后一行是我，年月那格空着，他没赢走我的。","The last line was me. The years were left blank. He never took mine."),
     BOTH("我把那一页撕下来，叠好，放进大衣。","I tore out the page, folded it and put it in my coat.")},
    // 船长三
    {BOTH("天上的骰子裂开缝，我的渡鸦全飞了上去。","When the die cracked, all my ravens flew up to it."),
     BOTH("它们绕着那道缝转了一夜，天亮才回来。","They circled the crack all night and came back at dawn."),
     BOTH("有一只嘴里叼着半截缆绳，是逆流之海那些船上的。","One carried a piece of rope from the ships of the Backward Sea."),
     BOTH("缝里能进东西，也能出东西。这件事我记下了。","Things can go in through that crack, and things can come out. I'll remember that.")},
    // 留影巫一
    {BOTH("我在灰港洗出这一路的照片，每张都拍着小骰子。","In Ash Harbor I developed the photos from the road. Every one showed small dice."),
     BOTH("照片上没有骰子，只有站着的人，衣服是各个年代的。","There were no dice in the prints. Only people standing there, dressed from many different times."),
     BOTH("他们全看着镜头。","They were all looking at the camera."),
     BOTH("我数了数，和我袋里的骰子一样多。","I counted them. As many as the dice in my bag.")},
    // 留影巫二
    {BOTH("我在白塔的暗房里找到一卷旧底片，盒上是我的字。","In a darkroom at the White Tower I found an old roll of film. The writing on the box was mine."),
     BOTH("第一张是空着的神殿，第二张是六把椅子。","The first frame was the empty hall of the gods. The second was six chairs."),
     BOTH("第三张是我自己，在椅子前面摆骰子。","In the third I was setting out dice in front of the chairs."),
     BOTH("后面全是黑的，有人把它们曝光了。","The rest were black. Someone had let the light in.")},
    // 留影巫三
    {BOTH("我拍下骰子上的裂缝，照片要等一夜才显出来。","I photographed the crack in the die. The print took all night to appear."),
     BOTH("缝里挤着很多张脸，有一张在说话。","Many faces were pressed together inside. One of them was speaking."),
     BOTH("我照着口型念了几遍，她叫的是我的名字。","I copied the shape of her mouth a few times. She was saying my name."),
     BOTH("我不认识她。","I don't know her.")},
    // 鸣钟人
    {BOTH("王庭的钟被我摘下来看过，钟舌上缠着一块布。","I took a look at the bell of the Ember Court. There was cloth wrapped around its tongue."),
     BOTH("敲钟人说，那天早上有士兵塞给他一袋钱，让钟晚一点响。","The Bell Ringer says a soldier paid him that morning to ring it late."),
     BOTH("钱他一个没花，全埋在空盔甲底下。","He never spent a coin. He buried it all under the empty armor.")},
    // 逐日兽
    {BOTH("逐日兽的脖子上有个项圈，磨得只剩半边。","The Sunchaser wears a collar, worn down to half its width."),
     BOTH("牌子上刻着王庭猎犬，第九。","The tag says Court Hound, Ninth."),
     BOTH("它的主人融掉那天，它追着那道光跑到太阳跟前，扑上去咬了一口。","The day its master melted, it chased the light up to the sun and bit it.")},
    // 天秤双生
    {BOTH("那对兄妹从前是两个人，为输赢吵了一架。","The twins used to be two people. They fought over who had won."),
     BOTH("哥哥先推了一把，两人一起开始化。","The brother pushed first, and both of them began to melt."),
     BOTH("化到一半他们握住了手，掉回地上，就成了现在这样。","Halfway gone, they took each other's hand and fell back to the ground as they are now.")},
    // 收税官
    {BOTH("收税官的箱子里，影子叠得像衣服一样整齐。","In the Tax Collector's chest, the shadows are folded as neatly as clothes."),
     BOTH("每件都别着欠条，最小的一件只有手掌大。","Each has a debt note pinned to it. The smallest is the size of a palm."),
     BOTH("欠条上写着：母亲代交，还差两枚铜钱。","The note reads: paid by the mother, two coins short.")},
    // 抄命人
    {BOTH("名册的纸是新的，字是旧的，他每年重抄一遍。","The paper in the register is new, but the words are old. He copies it out again every year."),
     BOTH("抄错过一次，有一家人去找了别人的骰子，找了三十年。","He got one line wrong, and a family spent thirty years looking for a stranger's die."),
     BOTH("他没告诉他们，那一行现在还错着。","He never told them. The line is still wrong.")},
    // 借时者
    {BOTH("借时者的屋里有几百只钟，每只都停在不同的时刻。","The Time Lender has hundreds of clocks, each stopped at a different time."),
     BOTH("钟底刻着输家的名字，停的是他们死的时候。","The loser's name is carved under each one. It stopped when they died."),
     BOTH("墙上还空着一颗钉子，旁边写着：船长。","One nail on the wall is still empty. Beside it he wrote: the captain.")},
    // 无字神
    {BOTH("无字神的桌上有一摞纸，每张都缺一个字。","On the Wordless God's desk is a stack of paper. One word is missing from every page."),
     BOTH("那是各地的旧律法，缺的是同一个字。","They are old laws from every land, and it is the same word each time."),
     BOTH("最底下是封家信，字还全着，他没舍得擦。","At the bottom is a letter from home. He could not bring himself to erase anything in it.")},
    // 倒悬天
    {BOTH("我站在倒悬天下面抬头，看见六座城的屋顶。","I stood under the Upturned Sky, looked up, and saw the roofs of six cities."),
     BOTH("烟囱还冒着烟，烟往下飘。","The chimneys were still smoking. The smoke drifted down."),
     BOTH("有扇窗推开，晾出一件湿衣服，水滴在我脸上。","A window opened and someone hung out a wet shirt. The water dripped on my face.")},
    // 空席之王
    {BOTH("空席之王的椅子下面压着一双旧鞋，鞋底磨穿了。","Under the King's chair is a pair of old shoes with the soles worn through."),
     BOTH("鞋里垫着灰港的船票，只买了单程。","Ash Harbor tickets line the insides. They are all one way."),
     BOTH("他走上来的那条路，和我走的是同一条。","He came up by the same road I did.")}
};
static constexpr FLine Prologues[3][MaxSentences]={
    {BOTH("我是王庭的祭司，看守世上最后一盆圣火。","I was a priest of the Ember Court. I guarded the last holy fire in the world."),
     BOTH("国王的士兵来抢火，我站在原地，没敢动。","The king's soldiers came to take it. I stood there, too afraid to move."),
     BOTH("我七岁的女儿捡起一把刀，挡在我前面。","My seven-year-old daughter picked up a knife and stood in front of me."),
     BOTH("她的身体当场融化，被吸进天上的骰子。","Her body melted on the spot and was pulled up into the die in the sky."),
     BOTH("我提着最后一点圣火出门。","I left with the last bit of holy fire."),
     BOTH("我要赢下神，把女儿要回来。","I will beat a god and get my daughter back.")},
    {BOTH("我是个跑船的船长。","I'm a ship's captain."),
     BOTH("借时者在骰桌上赢走我全船人剩下的年月。","At the dice table, the Time Lender won every year my crew had left."),
     BOTH("一夜之间，我的船员全都老死，魂变成渡鸦跟着我。","They all died of old age in one night. Their souls follow me as ravens."),
     BOTH("按神的规则，这不算杀人。","Under the god's rule, that isn't murder."),
     BOTH("我要是动手报仇，融掉的就是我。","If I attack him, I'm the one who melts."),
     BOTH("我要赢下神，废掉这条规则，再亲手杀掉借时者。","I will beat a god, end that rule, and kill the Time Lender myself.")},
    {BOTH("我有一台能拍到过去的相机。","I have a camera that can photograph the past."),
     BOTH("有一天，我对着天空按下快门。","One day I pointed it at the sky and took a picture."),
     BOTH("照片洗出来，天上没有骰子。","When it developed, there was no die up there."),
     BOTH("照片里只有我自己，站在神面前，正在跟神说话。","There was only me, standing in front of a god, talking."),
     BOTH("这件事我一点也不记得。","I don't remember any of it."),
     BOTH("我要走到神面前，问清楚我当年说过什么。","I will reach that god and ask what I said.")}
};
static constexpr FLine Endings[3][MaxSentences]={
    {BOTH("我赢下这位神，天上的骰子裂开一道缝。","I beat this god, and a crack opened in the die in the sky."),
     BOTH("我对着那道缝喊了一声女儿。","I called out to my daughter through the crack."),
     BOTH("我离她近了一步，可还有神没输给我。","I'm one step closer to her, but there are gods I haven't beaten."),
     BOTH("提灯里的火没灭，我接着走。","The fire in my lantern is still lit. I keep going.")},
    {BOTH("我赢下这位神，天上的骰子裂开一道缝。","I beat this god, and a crack opened in the die in the sky."),
     BOTH("肩上的渡鸦全都抬起头看。","Every raven on my shoulders looked up."),
     BOTH("规则还没废，借时者还活着。","The rule still stands, and the Time Lender is still alive."),
     BOTH("还有神没输给我，我去找下一位。","There are gods I haven't beaten. I'm going after the next one.")},
    {BOTH("我赢下这位神，天上的骰子裂开一道缝。","I beat this god, and a crack opened in the die in the sky."),
     BOTH("我举起相机，把那道缝拍下来。","I raised my camera and took a picture of the crack."),
     BOTH("我想问的话还没问到。","I still haven't had the chance to ask my question."),
     BOTH("还有神没输给我，我继续往上走。","There are gods I haven't beaten. I keep climbing.")}
};
static constexpr FLine Entrances[9][MaxSentences]={
    {BOTH("我是王庭的敲钟人，有一回敲晚了钟，整支军队当场化掉。","I rang the bell for the Ember Court. Once I rang too late, and a whole army melted."),
     BOTH("从那以后，谁要去找神，我都拦下来。","Since then, I stop anyone who goes looking for a god.")},
    {BOTH("逐日兽扑咬过太阳，半个身子融掉了。","The Sunchaser leapt at the sun, and half its body melted."),
     BOTH("现在它用剩下的半个身子堵着路，不让人再往天上走。","Now it blocks the road with the half that's left, so no one else goes up.")},
    {BOTH("我们兄妹共用一个身体，是骰局的裁判。","We are a brother and sister in one body, judges of the dice game."),
     BOTH("往上走的人大多回不来，过不了我们的秤，就回去。","Most who go up never come back. If you can't pass our scale, turn around.")},
    {BOTH("每场骰局我都抽一份钱，往上走的路归我管。","I take a cut of every dice game, and the road up is mine."),
     BOTH("付不起，就把影子留下。","If you can't pay, leave your shadow.")},
    {BOTH("所有融掉的人，名字都记在我的名册上。","Everyone who was melted is written in my list."),
     BOTH("你要是改了规则，我的名册就卖不出去，所以你过不去。","If you change the rule, my list won't sell. So you don't get past.")},
    {BOTH("我只赌年月，几千年没输过，还赢走过一整船人的寿命。","I only play for years. I haven't lost in thousands of them, and I once won a whole ship's lives."),
     BOTH("有人要去找神改规则，我就把他的年月也赢过来。","Anyone who goes up to change the rule, I win their years too.")},
    {BOTH("我把“杀”字从世上擦掉，规则的第一句是我写的。","I erased the word \"kill\" from the world. I wrote the first line of the rule."),
     BOTH("想动这条规则，先在桌上赢我。","If you want to touch that rule, beat me at the table first.")},
    {BOTH("我托着你头顶那颗骰子，融掉的人都由我吸上去。","I hold the die over your head. I pull up everyone who melts."),
     BOTH("你要拿走我的东西，就先掷赢我。","If you want what's mine, out-roll me first.")},
    {BOTH("我原是凡人，第一个赢下神的人。","I was human once, and the first to beat a god."),
     BOTH("我要了神的座位，坐上去身体就没了。你想要什么，先赢过我。","I asked for a god's seat, and sitting in it cost me my body. Beat me before you ask for anything.")}
};
static constexpr FLine Falls[9][MaxSentences]={
    {BOTH("那天军队化掉以后，天上掉下来很多小骰子。","When that army melted, a great many small dice fell from the sky."),
     BOTH("你手里那些，就是这么来的。","That's where the ones in your hand came from."),
     BOTH("每一颗里面都是一个人，你掷它，是他在替你出力。","There's a person inside each one. When you roll it, that person does the work for you."),
     BOTH("上去吧，别让人把你也捡走。","Go on up. Don't let anyone pick you up off the ground.")},
    {BOTH("逐日兽趴下来，吐出一直含在嘴里的小骰子。","The Sunchaser lies down and spits out a small die it has held in its mouth."),
     BOTH("骰子里传出一个男人的声音，在叫它回家。","A man's voice comes out of it, calling the beast home."),
     BOTH("那是它从前的主人，融掉以后缩在这颗碎块里。","That was its master, who melted and now lives in this little piece."),
     BOTH("你捡到的每一颗小骰子里，都关着这样一个人。","Every small die you pick up holds someone like that.")},
    {BOTH("哥哥说：你过了秤，可有件事得告诉你。","Brother: You passed the scale, but there's something you should know."),
     BOTH("妹妹说：同样大小的小骰子，放上秤，分量都不一样。","Sister: Small dice of the same size never weigh the same on our scale."),
     BOTH("哥哥说：因为每一颗里面都是一个人，人有轻有重。","Brother: Each one holds a person. Some people are heavier than others.")},
    {BOTH("神的规则只管动手，不管收钱。","The god's rule covers fighting. It says nothing about money."),
     BOTH("交不起抽成的人，我卷走他的影子，他夜里活活冻死。","If someone can't pay my cut, I roll up his shadow, and he freezes to death that night."),
     BOTH("天上的骰子一次也没找过我，因为我是掷骰子赢的。","The die in the sky has never come for me. I won it all with dice.")},
    {BOTH("名册可以给你看一眼。想查亲人在哪颗骰子里的，都拿命数跟我换。","You may have a look at the list. People paid me with years of life to find their family's die."),
     BOTH("有个母亲查完就老死在我桌前，我一根手指也没碰她。","One mother found hers and died of old age at my desk. I never laid a finger on her."),
     BOTH("只要会掷骰子，害多少人都不用受罚。","If you can play dice, you can hurt anyone you like and never pay for it.")},
    {BOTH("我赢过一整船人的年月，他们一夜之间全老死。","I won a whole ship's years, and they all died of old age in one night."),
     BOTH("天上的骰子动也没动。","The die in the sky didn't even twitch."),
     BOTH("规则拦得住拿刀的人，拦不住我这样的赌徒。","The rule stops a man with a knife. It doesn't stop a gambler like me."),
     BOTH("你们管这叫太平，我靠它活了几千年。","You call this peace. I've lived on it for thousands of years.")},
    {BOTH("你赢了我，抬头看，天上的骰子裂开一道缝。","You beat me. Look up: there's a crack in the die in the sky."),
     BOTH("这条规则是三位神一起立的。","Three gods made this rule together."),
     BOTH("另外两位还没输，规则照旧。","The other two haven't lost, so the rule still stands.")},
    {BOTH("我的手松了一点，骰子上出现一道缝。","My grip slipped a little, and a crack showed in the die."),
     BOTH("立规则的有三位神，我只是其中一位。","Three gods made the rule. I'm only one of them."),
     BOTH("只赢下我，它就只裂这么一道。","Beat only me, and that one crack is all you get.")},
    {BOTH("规则由三位神守着，我坐的是其中一位的座位。","Three gods hold the rule in place. I sit in the seat of one of them."),
     BOTH("你赢下我，骰子也只裂开一道缝。","Even if you beat me, the die only cracks."),
     BOTH("另外两位还坐着，规则还在。","The other two are still in their seats, and the rule still holds.")}
};
static constexpr FLine Losses[3][3]={
    {BOTH("我在灰港醒来，押上的东西全没了，提灯还亮着。","I woke in Ash Harbor. Everything I staked is gone, but my lantern is still lit."),
     BOTH("我在灰港睁开眼，钱袋空了，女儿还在天上，我得再走一趟。","I opened my eyes in Ash Harbor with an empty purse. She's still up there, so I go again."),
     BOTH("只差几步就见到神，我却躺回灰港，提着灯重新出发。","I was a few steps from a god. Now I'm back in Ash Harbor, setting out again with my lantern.")},
    {BOTH("我在灰港醒来，押上的东西没了，一只渡鸦在啄我的袖口。","I woke in Ash Harbor with nothing I staked. A raven was pecking at my cuff."),
     BOTH("我又看见灰港的屋顶，借时者还活着，我起身再去。","The roof of Ash Harbor again. The Time Lender is still alive, so I get up."),
     BOTH("我输在神的门口，在灰港醒来，渡鸦一只也没少。","I lost at the god's door and woke in Ash Harbor. Not one raven is missing.")},
    {BOTH("我在灰港醒来，押上的东西没了，那张照片还在怀里。","I woke in Ash Harbor. My stake is gone, but the photo is still inside my coat."),
     BOTH("我从灰港的长凳上坐起来，相机没丢，我接着走。","I sat up on a bench in Ash Harbor. I still have my camera, so I keep going."),
     BOTH("我差一点就能开口问神，现在人在灰港，得从头再来。","I was about to ask a god my question. Now I'm in Ash Harbor, starting over.")}
};
// By enemy id. The slot of the boss class stays empty.
static constexpr FLine OpponentNames[]={
    BOTH("值夜人","The Night Watchman"),
    BOTH("潜星者","The Star Diver"),
    BOTH("司历官","The Calendar Keeper"),
    BOTH("暮光双子","The Dusk Twins"),
    BOTH("",""),
    BOTH("扫灰人","The Ash Sweeper"),
    BOTH("补网人","The Net Mender"),
    BOTH("当铺伙计","The Pawn Clerk"),
    BOTH("验票员","The Ticket Inspector"),
    BOTH("校对员","The Proofreader"),
    BOTH("糊墙匠","The Paperhanger"),
    BOTH("拴船人","The Boat Keeper"),
    BOTH("押运队","The Convoy Crew"),
    BOTH("剪影师","The Shadow Cutter")
};
static constexpr FLine Arrivals[]={
    BOTH("他替人守夜，跟人赌谁先睡着，输的人一觉醒来老十岁。","He guards other people's nights and bets on who sleeps first. The loser wakes ten years older."),
    BOTH("他潜水打捞掉进海里的小骰子，输给他的人得替他下水。","He dives for small dice that fell in the sea. Anyone who loses to him has to dive for him."),
    BOTH("他赢走别人的日子，撕下那页日历，那一天你就没活过。","He wins your days and tears them off his calendar. You never lived them."),
    BOTH("哥哥赌白天，弟弟赌黑夜，输家只剩半天能睁眼。","One brother bets for daytime, the other for night. The loser can only stay awake for half of each day."),
    BOTH("",""),
    BOTH("他扫走化剩下的空盔甲，谁想认亲人，得跟他掷一把。","He sweeps up the empty armor. To claim a relative, you have to roll against him."),
    BOTH("他在倒流的海水里张网，捞住往天上飘的东西当赌注。","He nets the backward sea and stakes whatever he catches floating up."),
    BOTH("他收戒指、名字和记性当赌本，赎回去要用年月。","He takes rings, names and memories as stakes. Buying them back costs you years."),
    BOTH("他守着闸口，赢一局就收你一段路，你得重走一遍。","He guards the gate. Each game he wins takes a stretch of your road, and you walk it again."),
    BOTH("他专改赌约上的字，一天改成一年，签过名的照样得付。","He rewrites bets. One day becomes one year, and whoever signed still has to pay."),
    BOTH("他赢走别人家的门，用纸糊住，那家人再也进不去。","He wins people's front doors and papers them over. The family can never get back in."),
    BOTH("他赢走缆绳的另一头，输家的船永远离不开他的码头。","He wins the other end of your mooring rope. Your boat can never leave his dock."),
    BOTH("他们押送赢来的赌注给收税官，箱子里一直有人敲。","They haul stakes they've won to the Tax Collector. Something in the crates keeps knocking."),
    BOTH("他用剪刀收走输家的影子，再卖给丢了影子的人。","He snips off the loser's shadow and sells it to someone who lost theirs.")
};
static_assert(UE_ARRAY_COUNT(Arrivals)==FFloorRoute::Cast && UE_ARRAY_COUNT(OpponentNames)==FFloorRoute::Cast);
static constexpr FLine HeroNames[3]={
    BOTH("殉火祭司","The Ember Priest"),
    BOTH("渡鸦船长","The Raven Captain"),
    BOTH("留影巫","The Lens Witch")
};
// Two lines each on the hero page.
static constexpr FLine Selects[3]={
    BOTH("王庭看守圣火的祭司，七岁的女儿被融进了天上的骰子。\n他要赢下神，把女儿要回来。",
         "He guarded the holy fire. His seven-year-old daughter was melted into the die in the sky.\nHe means to beat a god and ask for her back."),
    BOTH("全船人的年月被借时者赢走，死去的船员变成渡鸦跟着她。\n她要废掉神的规则，亲手杀掉借时者。",
         "The Time Lender won her crew's years. The dead crew follow her as ravens.\nShe means to end the rule and kill him."),
    BOTH("她的相机拍到过去的自己，正站在神面前说话。\n她要找到神，问清自己当年说过什么。",
         "Her camera caught her past self standing before a god, talking.\nShe means to find the god and ask what she said.")
};
static constexpr FLine BossNames[9]={
    BOTH("鸣钟人","The Bell Ringer"),BOTH("逐日兽","The Sunchaser"),BOTH("天秤双生","The Scale Twins"),
    BOTH("收税官","The Tax Collector"),BOTH("抄命人","The Fate Scribe"),BOTH("借时者","The Time Lender"),
    BOTH("无字神","The Wordless God"),BOTH("倒悬天","The Upturned Sky"),BOTH("空席之王","The King of the Empty Seat")
};
static constexpr FLine Ruins[6]={
    BOTH("余烬王庭","The Ember Court"),BOTH("逆流之海","The Backward Sea"),
    BOTH("万名墓园","The Graveyard of Ten Thousand Names"),BOTH("白塔议会","The White Tower Council"),
    BOTH("无梦星群","The Dreamless Stars"),BOTH("空席","The Empty Seats")
};
static constexpr FLine Relics[6]={
    BOTH("空盔甲","Empty Armor"),
    BOTH("倒吊的船锚","Hanging Anchor"),
    BOTH("无人的墓碑","Empty Graves"),
    BOTH("敲得响的镜子","Tapping Mirror"),
    BOTH("指天的弩箭","Skyward Bolt"),
    BOTH("刺客的影子","Raiders' Shadows")
};
static constexpr FLine RelicNotes[6]={
    BOTH("国王派兵抢最后的圣火，士兵一拔剑就融化，盔甲还保持冲锋。","A king sent troops for the last holy fire. They drew swords and melted. The armor still charges."),
    BOTH("两支舰队开炮，船、人和海水一起被吸上天，海水从此倒流。","Two fleets opened fire. Ships, men and water were pulled up, and the sea has flowed backward since."),
    BOTH("一万人决战，全部融进骰子。墓里是空的，碑上只有名字。","Ten thousand fought and all melted into the die. Graves are empty. Stones bear only names."),
    BOTH("法师隔着千里下咒，以为不算动手，融到一半卡在镜子里。","Mages cursed from far off, thinking it didn't count. Half melted, they are stuck in mirrors."),
    BOTH("占星师造巨弩要射下骰子，扣扳机那一刻射手全部融掉。","Astrologers built a crossbow to shoot down the die. The archers melted as they pulled the trigger."),
    BOTH("一队刺客带刀闯进神的大殿，身体全融掉，影子留在六把椅子旁。","Armed raiders broke into the hall of the gods. They melted. Shadows remain by the six chairs.")
};
static constexpr FLine RecycleNote=BOTH("收骰子的老太婆摆的箱子，不要的骰子丢进去就拿不回来。","An old dice collector set out this box. A die you drop in never comes back.");
static constexpr FLine LockerNote=BOTH("输家押下的东西锁在这排柜子里，守柜的魔物准你挑一件。","Losers' stakes are locked in here. The creature on guard lets you take one.");
static constexpr FLine WorkshopNote=BOTH("缺两根手指的匠人开的台子，能把骰面改大或改小一点。","A craftsman missing two fingers runs it. He can raise or lower one face by a little.");
static constexpr FLine ArtisanNote=BOTH("老工匠能把骰子的一面改成任意点数，每颗他只肯动一次。","The old artisan can set one face to any number. He'll only work on each die once.");
static constexpr FLine CopierNote=BOTH("白塔法师开的镜室，把骰子照一照，就能多出一颗一样的。","A White Tower mage runs it. Hold a die to the mirror and you get a second one just like it.");
static constexpr FLine RestNote=BOTH("赶路人合伙看守的屋子，可以睡一觉，或者找工匠改骰子。","Travelers take turns guarding this room. Sleep here, or ask the artisan to change a die.");
static constexpr FLine ClockNote=BOTH("守钟老人的屋子，停着的钟肚子里藏着稀罕骰子，让你带走。","An old man keeps this clock from running. A rare die sits inside it, yours to take.");
static constexpr FLine DivingNote=BOTH("看桥的魔物开的赌局，跳过去替你改两颗骰子，掉下去会受伤。","A creature runs a wager here. Make the jump and two dice get changed. Fall and you get hurt.");
static constexpr FLine AidNote=BOTH("专治输家的医生开的，能包扎伤口，也能让你带走一卷绷带。","A doctor who treats losers runs it. Get patched up, or take a roll of bandage with you.");
static constexpr FLine LostNote=BOTH("拾荒人看着这间屋，你赢过的对手落下的骰子可以领。","A scavenger minds it. Claim a die left by an opponent you've beaten.");
static constexpr FLine LaneNote=BOTH("守路人开的靶场，挑一位对手试掷，够分就拿走他的骰子。","The road guards run it. Pick an opponent, roll enough points, and take their die.");
static constexpr FLine ShopNote=BOTH("跟着赶路人跑的商人开的，卖骰子和旧装备，也收钱替你处理骰子。","A trader who follows travelers sells dice and old gear, and will get rid of a die for a fee.");
static constexpr FLine Intro=BOTH("六支军队在动手那天融进天上的骰子，这里记着他们的下场。","Six armies melted into the die in the sky the day they attacked. This is what became of them.");
static constexpr FLine Victory=BOTH("天上的骰子裂开一道缝","A crack opens in the die in the sky.");
// The title of a lost run. The run keeps the Chinese one.
static constexpr FLine Defeated=BOTH("灰港醒来","Waking in Ash Harbor");
static constexpr FLine Missing=BOTH("残件未收录","Nothing filed yet");
static constexpr FLine Filed=BOTH("残件入档","Filed");

static TArray<FString> List(const FLine (&Row)[MaxSentences])
{
    TArray<FString> Out;
    for(const FLine& L:Row) if(L.Zh) Out.Add(Say(L));
    return Out;
}

TArray<FString> Words(EShot Kind,int32 Hero,int32 Boss)
{
    const bool Who=Hero>=0 && Hero<3, Which=Boss>=0 && Boss<9;
    switch(Kind){
    case EShot::World:return List(World);
    case EShot::Prologue:return Who?List(Prologues[Hero]):TArray<FString>();
    case EShot::Ending:return Who?List(Endings[Hero]):TArray<FString>();
    case EShot::Entrance:return Which?List(Entrances[Boss]):TArray<FString>();
    case EShot::Fall:return Which?List(Falls[Boss]):TArray<FString>();
    default:return {};
    }
}

TArray<FString> Chapter(int32 Id)
{
    return Id>=1 && Id<=FChapters::Count?List(Chapters[Id-1]):TArray<FString>();
}

FString Condition(int32 Id)
{
    static constexpr FLine Who[3]={BOTH("祭司","The Priest"),BOTH("船长","The Captain"),BOTH("留影巫","The Witch")};
    static constexpr FLine Layers[3]={BOTH("一","1"),BOTH("二","2"),BOTH("三","3")};
    if(Id>=1 && Id<=FChapters::Role){
        const TCHAR* Hero=Say(Who[(Id-1)/3]);
        const TCHAR* Layer=Say(Layers[(Id-1)%3]);
        return bInEnglish?FString::Printf(TEXT("Joins after %s clears Layer %s"),Hero,Layer):
            FString::Printf(TEXT("%s打过第%s层后加入"),Hero,Layer);
    }
    if(Id>FChapters::Role && Id<=FChapters::Count){
        const TCHAR* Boss=Say(BossNames[Id-FChapters::Role-1]);
        return bInEnglish?FString::Printf(TEXT("Joins after you beat %s"),Boss):FString::Printf(TEXT("赢过%s后加入"),Boss);
    }
    return FString();
}

const TCHAR* Arrival(int32 Enemy)
{
    return Enemy>=0 && Enemy<FFloorRoute::Cast?Say(Arrivals[Enemy]):TEXT("");
}

const TCHAR* BossEntrance(int32 Boss)
{
    return Boss>=0 && Boss<9?Say(Entrances[Boss][0]):TEXT("");
}

const TCHAR* BossTitle(int32 Boss)
{
    return Boss>=0 && Boss<9?Say(BossNames[Boss]):TEXT("");
}

bool IsLatin(const FString& Sentence)
{
    for(TCHAR C:Sentence) if(C>=0x2E80) return false;
    return true;
}

float Seconds(const FString& Sentence)
{
    return FMath::Max(2.5f,1.2f+(IsLatin(Sentence)?.045f:.11f)*Sentence.Len());
}

TArray<FString> Wrap(const FString& Sentence)
{
    const bool Latin=IsLatin(Sentence);
    const int32 One=Latin?64:32, Widest=Latin?72:34;
    const int32 N=Sentence.Len();
    if(N<=One) return {Sentence};
    const FString Marks=TEXT("，。、；：！？”）》,.;:!?)—");
    auto Mark=[&](TCHAR C){int32 At;return Marks.FindChar(C,At);};
    // English breaks between words; Chinese after the punctuation nearest the
    // middle, if both halves fit.
    int32 Index=INDEX_NONE, Best=N/2;
    for(int32 B=FMath::Max(1,N-Widest);B<=FMath::Min(N-1,Widest);++B){
        const bool Fits=Latin?Sentence[B-1]==TEXT(' ') && !Mark(Sentence[B]):Mark(Sentence[B-1]) && !Mark(Sentence[B]);
        if(Fits && (Index==INDEX_NONE || FMath::Abs(B-N/2)<FMath::Abs(Index-N/2))) Index=B;
    }
    if(Index!=INDEX_NONE) Best=Index;
    else while(Best<N-1 && Mark(Sentence[Best])) ++Best;
    return {Sentence.Left(Best),Sentence.Mid(Best)};
}

bool WorldDue(int32 Folio)
{
    return !(Folio&(7<<24));
}

const TCHAR* Defeat(int32 Hero,int32 Layer)
{
    return Hero>=0 && Hero<3 && Layer>=1 && Layer<=3?Say(Losses[Hero][Layer-1]):TEXT("");
}

const TCHAR* Room(FFloorRoute::ERoom Type)
{
    using E=FFloorRoute::ERoom;
    switch(Type){
    case E::Recycle:return Say(RecycleNote);
    case E::Locker:return Say(LockerNote);
    case E::Workshop:return Say(WorkshopNote);
    case E::Artisan:return Say(ArtisanNote);
    case E::Copier:return Say(CopierNote);
    case E::Rest:return Say(RestNote);
    case E::Clock:return Say(ClockNote);
    case E::Diving:return Say(DivingNote);
    case E::Aid:return Say(AidNote);
    case E::Lost:return Say(LostNote);
    case E::Lane:return Say(LaneNote);
    case E::Shop:return Say(ShopNote);
    default:return TEXT("");
    }
}

// What is said on the way into a room. Order and wording follow script.md.
const TCHAR* RoomEnglish(FFloorRoute::ERoom Type)
{
    using E=FFloorRoute::ERoom;
    switch(Type){
    case E::Fight: return TEXT("The Watchman's Gift");
    case E::Aid: return TEXT("Infirmary");
    case E::Locker: return TEXT("Sealed Lockers");
    case E::Lost: return TEXT("Lost and Found");
    case E::Workshop: return TEXT("Repair Bench");
    case E::Artisan: return TEXT("Artisan");
    case E::Copier: return TEXT("Mirror Room");
    case E::Rest: return TEXT("Lounge");
    case E::Clock: return TEXT("Stopped Clock");
    case E::Diving: return TEXT("Broken Bridge");
    case E::Lane: return TEXT("Training Yard");
    case E::Recycle: return TEXT("Discard Bin");
    case E::Shop: return TEXT("Shop");
    default: return TEXT("");
    }
}

const FRoomTalk* RoomTalk(FFloorRoute::ERoom Type)
{
    using E=FFloorRoute::ERoom;
    static const FRoomTalk LostTalk{{
        BOTH("屋里蹲着个蒙围巾的人，正把骰子一颗颗摆到布上。","Someone in a scarf crouches inside, setting dice out on a cloth one by one."),
        BOTH("“别踩。”那人头也没抬，“你打完就走，东西掉一地，都是我跟在后面捡的。”","\"Watch your feet.\" They don't look up. \"You win and walk off, and things fall everywhere. I'm the one who picks them up.\""),
        BOTH("“这几颗是输给你的人掉的，按规矩归你。拿一颗走，剩下的归我，我还得吃饭。”","\"These fell from people who lost to you, so by the rules they're yours. Take one. The rest are mine. I have to eat.\""),
        },
        BOTH("挑一颗骰子","Pick a die"),
        BOTH("你一直跟着我？","Have you been following me?"),
        BOTH("“跟着你捡得多。上个月我跟的那位，三天就去灰港躺着，害我白走一趟。”","\"I find more behind you. The last one I followed was flat on his back in Ash Harbor after three days. Waste of a trip.\""),
        BOTH("“又捡到几颗你的。挑吧。”","\"Found a few more of yours. Go on, pick.\"")};
    static const FRoomTalk AidTalk{{
        BOTH("医生用牙咬断线头，抬眼看了看你的手。","The doctor bites off a thread and glances up at your hands."),
        BOTH("“坐。输的人我天天见，赢了还流血的少见。”","\"Sit. I see losers every day. Winners who bleed are rare.\""),
        BOTH("“药只剩这一点。现在给你包上，或者你带一卷绷带走。”","\"This is all the medicine I have left. I can dress it now, or you can take a roll of bandage.\""),
        },
        BOTH("看伤","Get treated"),
        BOTH("要多少钱？","What do I owe you?"),
        BOTH("“上一个客人多付了一份。他说要是他没回来，就算给后面的人。”","\"The last patient paid double. He said if he didn't come back, it was for whoever came next.\""),
        BOTH("“又是你。袖子卷起来。”","\"You again. Roll up your sleeve.\"")};
    static const FRoomTalk LockerTalk{{
        BOTH("一排铁柜前趴着只长耳朵的魔物，脖子上挂满钥匙。","A long-eared creature lies in front of a row of iron lockers, keys all around its neck."),
        BOTH("“输家押的东西都在这儿。没人来赎，柜子快塞不下。”","\"Losers' stakes, all of it. Nobody buys them back, and I'm running out of room.\""),
        BOTH("“你拿一颗走。想多翻两个柜子也行，柜门会咬人。”","\"Take one die. You can dig through two more lockers, but the doors bite.\""),
        },
        BOTH("打开柜子","Open a locker"),
        BOTH("为什么没人来赎？","Why does nobody buy them back?"),
        BOTH("“赎东西要用年月付。大多数人算一算，就说那东西不是自己的。”","\"You pay in years. Most people do the sum and say it was never theirs.\""),
        BOTH("魔物认出你，把钥匙叼过来。","The creature remembers you and brings the key in its teeth.")};
    static const FRoomTalk WorkshopTalk{{
        BOTH("匠人用三根手指夹着锉刀，正在磨一颗骰子。","The craftsman holds a file in three fingers, grinding down a die."),
        BOTH("“少的那两根，年轻时押掉的。剩下的够用。”","\"I bet the other two when I was young. These are enough.\""),
        BOTH("“骰子放上来。磨低一点、垫高一点都行，再多就要裂。”","\"Put a die up here. I can grind a face down or build it up a little. Any more and it cracks.\""),
        },
        BOTH("修一颗骰子","Work on a die"),
        BOTH("手指不想赢回来？","Don't you want to win them back?"),
        BOTH("“想过。可我现在拿锉刀比从前稳，就没去。”","\"I thought about it. But my hand is steadier now than it was with five, so I never went.\""),
        BOTH("“坐吧，锉刀还热着。”","\"Sit. The file's still warm.\"")};
    static const FRoomTalk ArtisanTalk{{
        BOTH("老工匠掂了掂你的骰袋，把灯拉近。","The old artisan weighs your dice bag in one hand and pulls the lamp closer."),
        BOTH("“一颗骰子我只动一次刀。再动，里面的人会疼。”","\"I cut each die once. Cut it again and the person inside feels it.\""),
        BOTH("“挑一颗，指一面，几点你说了算。”","\"Pick a die, point to a face, and name the number.\""),
        },
        BOTH("改一颗骰子","Change a die"),
        BOTH("里面真有人？","There's really someone inside?"),
        BOTH("“夜里放在枕头边听一听。别挑太老的，话多。”","\"Put one by your pillow tonight and listen. Not an old one. They talk too much.\""),
        BOTH("“刀磨好了。这回动哪颗？”","\"The knife's sharp. Which one this time?\"")};
    static const FRoomTalk CopierTalk{{
        BOTH("屋里挂满镜子。法师从最里面那面镜子里朝你招手。","The room is full of mirrors. A mage waves at you from inside the farthest one."),
        BOTH("“我出不去，手艺还在。把骰子贴到镜面上。”","\"I can't get out, but I can still work. Press a die against the glass.\""),
        BOTH("“镜子里那颗也归你。别问我哪颗是原来的。”","\"The one in the mirror is yours too. Don't ask me which came first.\""),
        },
        BOTH("照一颗骰子","Copy a die"),
        BOTH("你在里面多久了？","How long have you been in there?"),
        BOTH("“外面的衣服样式换过三回。现在这种领子不好看。”","\"Long enough to see fashions change three times. I don't care for the new collars.\""),
        BOTH("“站近点，别照歪。”","\"Stand closer, or it comes out crooked.\"")};
    static const FRoomTalk RestTalk{{
        BOTH("火炉边坐着两个赶路的人，给你挪出半张长凳。","Two travelers by the stove shift over and give you half the bench."),
        BOTH("“这屋谁来谁添柴。你睡吧，我们替你看着骰子。”","\"Whoever comes adds wood. Get some sleep. We'll watch your dice.\""),
        BOTH("“不想睡的话，里屋的老工匠还没收摊。”","\"If you're not tired, the old artisan in the back is still working.\""),
        },
        BOTH("坐下来","Sit down"),
        BOTH("你们要去哪？","Where are you headed?"),
        BOTH("“去把房子赢回来。走了两年，房子什么样都快记不清。”","\"To win my house back. It's been two years. I can barely remember what it looked like.\""),
        BOTH("“柴给你留着呢。”","\"We saved you some wood.\"")};
    static const FRoomTalk ClockTalk{{
        BOTH("一个老人用肩膀顶着钟摆，不让它动。","An old man holds the pendulum still with his shoulder."),
        BOTH("“帮我扶一会儿。”你扶住钟摆，他从钟肚子里摸出一颗骰子。","\"Hold this for me.\" You steady the pendulum, and he pulls a die from inside the clock."),
        BOTH("“给你。钟一走起来，它就要被齿轮咬碎。”","\"Take it. If the clock starts again, the gears will chew it up.\""),
        },
        BOTH("看看那颗骰子","Look at the die"),
        BOTH("为什么不让钟走？","Why not let it run?"),
        BOTH("“它敲到十二下，我女婿就得去赴一场赌局。我顶了十一年。”","\"When it strikes twelve, my son-in-law has to sit down to a wager. I've held it for eleven years.\""),
        BOTH("老人换了一边肩膀。“来得正好。”","The old man has switched shoulders. \"Good timing.\"")};
    static const FRoomTalk DivingTalk{{
        BOTH("桥中间断开一截，魔物坐在对面的断口上晃着腿。","The bridge is broken in the middle. A creature sits on the far edge, swinging its legs."),
        BOTH("“我赌你跳不过来。”","\"I bet you can't make the jump.\""),
        BOTH("“跳过来，我替你改两颗骰子。掉下去，自己爬上来。”","\"Make it, and I'll change two of your dice. Fall, and you climb back up yourself.\""),
        },
        BOTH("走到桥边","Step up to the edge"),
        BOTH("跳过去的人多吗？","Do many make it?"),
        BOTH("“一半。另一半也爬上来了，就是气得不肯跟我说话。”","\"Half. The other half climb out too. They just won't speak to me.\""),
        BOTH("“桥没修，我也没走。”","\"The bridge isn't fixed, and I haven't left.\"")};
    static const FRoomTalk LaneTalk{{
        BOTH("守路人把三个草靶扶正，靶上各贴着一张画像。","A road guard straightens three straw targets, each with a portrait pinned to it."),
        BOTH("“路上的对手都在这儿。挑一个，掷满三十分，他的骰子你拿走。”","\"These are people you'll meet on the road. Pick one, roll thirty points, and take their die.\""),
        },
        BOTH("挑一个靶子","Pick a target"),
        BOTH("他们的骰子怎么在你手里？","How did you get their dice?"),
        BOTH("“他们来练手，走的时候忘了拿。我也没追出去喊。”","\"They came to practice and left them behind. I didn't run after them.\""),
        BOTH("“靶子刚换过草。”","\"Fresh straw today.\"")};
    static const FRoomTalk RecycleTalk{{
        BOTH("老太婆守着一只木箱，箱盖上开了条缝。","An old woman sits by a wooden box with a slot in the lid."),
        BOTH("“不听话的骰子塞进来。进去就别想再要回去。”","\"Put in a die that won't behave. Once it's in, don't ask for it back.\""),
        },
        BOTH("丢掉一颗骰子","Discard a die"),
        BOTH("你拿它们做什么？","What do you do with them?"),
        BOTH("“放在窗台上晒太阳。在你袋子里，它们多久没见过光？”","\"I set them on my windowsill in the sun. How long since they saw any light in that bag of yours?\""),
        BOTH("“又有不听话的？”","\"Another one misbehaving?\"")};
    static const FRoomTalk ShopTalk{{
        BOTH("商人掀开车上的油布，灰扬得到处都是。","The trader throws back the tarp on the cart, and dust goes everywhere."),
        BOTH("“我跟着赶路人走，谁输光了，我就收谁的东西。看中什么自己拿，先付钱。”","\"I follow the travelers. When someone loses everything, I buy what's left. Help yourself. Pay first.\""),
        },
        BOTH("看看货","See the goods"),
        BOTH("生意好吗？","How's business?"),
        BOTH("“你们越爱赌，我的车越重。上个月换了两回轮子。”","\"The more you people bet, the heavier my cart gets. I changed the wheels twice last month.\""),
        BOTH("“货换过一批。”","\"New stock since last time.\"")};
    static const FRoomTalk FightTalk{{
        BOTH("值夜人把灯往旁边挪了挪，在口袋里翻找。","The night watchman nudges his lantern aside and searches his pockets."),
        BOTH("“愿赌服输。这几颗是我守夜时捡的，你挑一颗。”","\"A bet is a bet. I found these on my rounds. Pick one.\""),
        BOTH("“往前走吧。到了灰港，别说是我放你过去的。”","\"Go on ahead. If you end up in Ash Harbor, don't say I let you through.\""),
        },
        BOTH("挑一颗骰子","Pick a die"),
        BOTH("你每晚都一个人守？","Do you keep watch alone every night?"),
        BOTH("“灯亮着就不算一个人。”","\"Not while the lantern's lit.\""),
        {}};
    switch(Type){
    case E::Lost: return &LostTalk;
    case E::Aid: return &AidTalk;
    case E::Locker: return &LockerTalk;
    case E::Workshop: return &WorkshopTalk;
    case E::Artisan: return &ArtisanTalk;
    case E::Copier: return &CopierTalk;
    case E::Rest: return &RestTalk;
    case E::Clock: return &ClockTalk;
    case E::Diving: return &DivingTalk;
    case E::Lane: return &LaneTalk;
    case E::Recycle: return &RecycleTalk;
    case E::Shop: return &ShopTalk;
    case E::Fight: return &FightTalk;
    default: return nullptr;
    }
}

const TCHAR* OpponentTitle(int32 Enemy)
{
    return Enemy>=0 && Enemy<FFloorRoute::Cast?Say(OpponentNames[Enemy]):TEXT("");
}

const TCHAR* HeroTitle(int32 Hero){return Hero>=0 && Hero<3?Say(HeroNames[Hero]):TEXT("");}
const TCHAR* VictoryLine(){return Say(Victory);}
const TCHAR* LossTitle(){return Say(Defeated);}
const TCHAR* ArchiveIntro(){return Say(Intro);}
const TCHAR* Unfiled(){return Say(Missing);}
const TCHAR* Ruin(int32 Side){return Side>=0 && Side<6?Say(Ruins[Side]):TEXT("");}
const TCHAR* Relic(int32 Side){return Side>=0 && Side<6?Say(Relics[Side]):TEXT("");}
const TCHAR* RelicNote(int32 Side){return Side>=0 && Side<6?Say(RelicNotes[Side]):TEXT("");}
FString Archive(int32 Side)
{
    return Side>=0 && Side<6?FString::Printf(TEXT("%s    %s    %s"),Say(Filed),Ruin(Side),Relic(Side)):FString();
}
#undef BOTH

FSceneKey Origin(int32 Hero)
{
    if(Hero==1) return {ESite::Mooring,1};
    if(Hero==2) return {ESite::Proofroom,3};
    return {ESite::Sweeper,1};
}

int32 SeenBit(EShot Kind,int32 Hero)
{
    if(Hero<0 || Hero>=3) return 0;
    return Kind==EShot::Prologue?1<<(24+Hero):Kind==EShot::Ending?1<<(27+Hero):0;
}

void ReadFolio(int32 Bits,FFloorPlay& F)
{
    F.Unlocked=(Bits>>15)&3;
    F.Records=Bits&32767;
    const int32 Beaten=F.Records>>6;
    const int32 Before=Beaten&0700?3:Beaten&070?2:Beaten&7?1:0;
    for(int32 I=0;I<3;++I) F.Depth[I]=Bits&(1<<23)?(Bits>>(17+2*I))&3:Before;
}

int32 VictoryFolio(int32 Previous,const FFloorPlay& F)
{
    int32 Bits=(Previous & ~0x00ffffff)|(1<<23)|(F.Unlocked<<15)|F.Records;
    for(int32 I=0;I<3;++I) Bits|=F.Depth[I]<<(17+2*I);
    return Bits;
}

const FBoonText& BoonText(int32 Id)
{
    static const FBoonText All[FFloorRoute::Boons]={
        {{TEXT("掉下来的钱"),TEXT("Fallen Coins")},{TEXT("金币 +40"),TEXT("Gold +40")},
         {TEXT("王庭士兵的军饷，没来得及花。"),TEXT("Army pay from the Ember Court, never spent.")}},
        {{TEXT("湿行李"),TEXT("Wet Luggage")},{TEXT("随机获得 1 件装备"),TEXT("Gain 1 random piece of gear")},
         {TEXT("舰队的箱子，海水还没控干。"),TEXT("A chest from the fleet, still dripping.")}},
        {{TEXT("多出来的一颗"),TEXT("One Extra")},{TEXT("三颗普通骰子选 1 颗"),TEXT("Pick 1 of 3 common dice")},
         {TEXT("云里掉下来的，里面的人还在睡。"),TEXT("It fell from the clouds. Whoever is inside is still asleep.")}},
        {{TEXT("刻刀"),TEXT("Carving Knife")},{TEXT("一颗骰子改 1 面，改成 1–6 点"),TEXT("Change 1 face of a die to any value from 1 to 6")},
         {TEXT("白塔法师用过，刀口缺一块。"),TEXT("A White Tower mage used it. The blade is chipped.")}},
        {{TEXT("旧盔甲"),TEXT("Old Armor")},{TEXT("前 3 场战斗，第一轮格挡 +8"),TEXT("Block +8 in the first round of your next 3 fights")},
         {TEXT("里面的人化成水，扣子还扣着。"),TEXT("The man inside melted. The buckles are still done up.")}},
        {{TEXT("押上年月"),TEXT("Years Staked")},{TEXT("生命 −20，随机获得 2 件装备"),TEXT("Health −20. Gain 2 random pieces of gear")},
         {TEXT("签名那栏已经替你填好。"),TEXT("Your name is already on the line.")}},
        {{TEXT("半张赌约"),TEXT("Half a Wager")},{TEXT("生命 −15，三颗稀有骰子选 1 颗"),TEXT("Health −15. Pick 1 of 3 rare dice")},
         {TEXT("另外半张还在天上。"),TEXT("The other half is still up there.")}},
        {{TEXT("空白的骰子"),TEXT("Blank Die")},{TEXT("加入 1 颗空白诅咒骰，赢 2 场后消失。金币 +60"),TEXT("Gain 1 blank cursed die. It is gone after 2 wins. Gold +60")},
         {TEXT("六个面都磨平了，还在发烫。"),TEXT("All six faces worn flat, and still warm.")}},
        {{TEXT("换一颗"),TEXT("A Trade")},{TEXT("生命 −10，一颗起手骰换成随机精制骰"),TEXT("Health −10. Trade 1 starting die for a random fine die")},
         {TEXT("换走的那颗会往天上飞。"),TEXT("The one you give up flies back to the sky.")}},
    };
    return All[FMath::Clamp(Id,0,FFloorRoute::Boons-1)];
}

int32 NewSide(int32 Before,int32 After)
{
    const int32 New=(After & ~Before)&63;
    for(int32 I=0;I<6;++I) if(New&(1<<I)) return I;
    return INDEX_NONE;
}

void FHalf::Observe(int32 Before,int32 After,int32 MaxHP)
{
    if(After<=0){bPending=false;return;}
    if(!bPlayed && Before>MaxHP/2 && After<=MaxHP/2) bPending=true;
}

bool FHalf::Take(bool Follow,bool Alive)
{
    if(!Alive) bPending=false;
    if(Follow || !bPending || bPlayed) return false;
    bPending=false;
    bPlayed=true;
    return true;
}
}

const TCHAR* FFloorHeroes::Story(int32 Hero)
{
    return Hero>=0 && Hero<HeroCount?DiceTable::Story::Say(DiceTable::Story::Selects[Hero]):TEXT("");
}
}
