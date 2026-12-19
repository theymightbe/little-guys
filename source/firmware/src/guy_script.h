/* SPDX-License-Identifier: GPL-3.0-only */
/* Made by port/script.py from the browser prototype: his words, his font, his colours. Do not edit. */
#ifndef GUY_SCRIPT_H
#define GUY_SCRIPT_H
#include "guy_music.h"
static const char *const NAMES[73] = {
    "egg",
    "fluffy",
    "jelly-kid",
    "sprouty",
    "hook-worm",
    "lumpy",
    "copter-baby",
    "blob-pup",
    "puff-kid",
    "jelly-kid",
    "copter-kid",
    "hooky",
    "wavy blob",
    "cyber diva",
    "tin robo",
    "cool cheetah",
    "bowl-kid",
    "snack cub",
    "cloud sprite",
    "gear bot",
    "sprout bud",
    "teen puff",
    "teen ghost",
    "teen copter",
    "teen hook",
    "teen blob",
    "teen diva",
    "cyber cadet",
    "teen cheetah",
    "cereal teen",
    "crunch teen",
    "ghost skull",
    "rotor teen",
    "cyber diva",
    "cyber cop",
    "cool cheetah",
    "sea captain",
    "striped tiger",
    "vampire count",
    "clover elf",
    "toucan bird",
    "chip bunny",
    "mega puff",
    "copter boss",
    "hook beast",
    "jelly emperor",
    "wavy boss",
    "cheese puff fox",
    "cookie pal",
    "soda can bot",
    "popcorn kernel",
    "waffle crown",
    "pretzel twist",
    "diva cop",
    "cyber cheetah",
    "weirdo amalgam",
    "cyber vampire",
    "captain tiger",
    "snack overlord",
    "mega bot",
    "shiny prism form",
    "prickle",
    "mostly ears",
    "matchstick",
    "lost sock",
    "chipped cup",
    "one eye",
    "hoodie lizard",
    "shaggy teen",
    "moody moth",
    "brace cactus",
    "tired toaster",
    "long frog",
};
#define N_NAMES 73
static const char *const HEADNAME[26] = {
    "potato",
    "stone",
    "gummy",
    "sock",
    "puff",
    "blob",
    "jelly",
    "ghost",
    "waffle",
    "popcorn",
    "burr",
    "cup",
    "furball",
    "cactus",
    "toaster",
    "mop",
    "gem",
    "fox",
    "can",
    "robot",
    "mech",
    "bunny",
    "rug",
    "dumpling",
    "pinecone",
    "trash can",
};
#define N_HEADNAME 26
static const char *const HATNAME[34] = {
    "rooty",
    "mossy",
    "fruity",
    "woolly",
    "officer",
    "sailor",
    "captain",
    "pirate",
    "fancy",
    "lucky",
    "sporty",
    "royal",
    "neat",
    "slick",
    "iron",
    "pigtail",
    "pilot",
    "furry",
    "tin",
    "fluffy",
    "mega",
    "cozy",
    "long-eared",
    "sprouty",
    "copter",
    "moth",
    "breakfast",
    "prickly",
    "shaggy",
    "radio",
    "cloudy",
    "doughy",
    "mossy",
    "smelly",
};
#define N_HATNAME 34
static const char *const NTH[10] = {
    "first",
    "second",
    "third",
    "fourth",
    "fifth",
    "sixth",
    "seventh",
    "eighth",
    "ninth",
    "tenth",
};
#define N_NTH 10
static const char *const KEYNAME[12] = {
    "c",
    "d flat",
    "d",
    "e flat",
    "e",
    "f",
    "f sharp",
    "g",
    "a flat",
    "a",
    "b flat",
    "b",
};
#define N_KEYNAME 12
static const char *const NEWBORN[16] = {
    "oh, it's you.",
    "you waited for me.",
    "so this is it?",
    "i heard you through the shell.",
    "is it morning?",
    "are you the one outside?",
    "i was folded up.",
    "it was dark in there.",
    "say something.",
    "i'm new here.",
    "i'm out.",
    "are you my first sound?",
    "you're very big.",
    "where am i now?",
    "i just got here.",
    "is it always this bright?",
};
#define N_NEWBORN 16
static const char *const BECAME[5] = {
    "well. look what you did.",
    "i knew i was special. now you know too.",
    "don't bow. all right, a little.",
    "this is as good as i get. take it in.",
    "you didn't expect this. i did.",
};
#define N_BECAME 5
static const char *const GOLDEN[4] = {
    "i'm a rare one. so are you, i think.|play.",
    "you don't get many like me.|play.",
    "yes, this is my real color.|play.",
    "you got lucky with me. don't waste it.|play.",
};
#define N_GOLDEN 4
static const char *const KID[14] = {
    "well? play something.",
    "so it's @. if you insist.|play.",
    "don't be shy. it's only me. play.",
    "i'm hungry. i eat notes. play.",
    "go on. i'm on your side.",
    "i've been looking forward to this.|play.",
    "you do know how this works?|you play. i eat.",
    "anything. i'm not picky yet. play.",
    "come on. i'm growing here. play.",
    "take your time. i'm happy to wait. play.",
    "@. that was your idea, remember.|play.",
    "i'm all yours. play.",
    "go on, thumbs. play.",
    "talk to me. with your fingers. play.",
};
#define N_KID 14
static const char *const HEIR[4] = {
    "the last one got @.|what do i get? play.",
    "all i hear about is @.|my turn now. play.",
    "yes, i heard @.|through a shell. play.",
    "@ was fine.|i plan to be better. play.",
};
#define N_HEIR 4
static const char *const GARDEN[5] = {
    "all these plants, and nobody to talk to.|play.",
    "the others left plants.|i'll leave opinions. play.",
    "nice garden. who does the work?|not me. play.",
    "it's getting crowded in here. play.",
    "you've had a lot of us, haven't you?|play.",
};
#define N_GARDEN 5
static const char *const TEASE[13] = {
    "that's it? i got up for that.",
    "i've eaten better.",
    "you can do better. we both know it.",
    "were you even looking at the keys?",
    "hello? is your mind somewhere else?",
    "i'm hungry, and you give me that.",
    "i won't say it was bad.|i'll just look at you.",
    "did you mean to do that? be honest.",
    "take a breath. now try it awake.",
    "i've met rocks with more to say.",
    "that'll do. barely.",
    "i chewed on that. not for long.",
    "was that the warm-up?",
};
#define N_TEASE 13
static const char *const MORE[15] = {
    "more. i'm still hungry.",
    "again. something different this time.",
    "go on. i was just getting comfortable.",
    "don't stop now. i was enjoying it.",
    "i'm still here. i like it here. play.",
    "i'm bigger now. i need more.",
    "another. please. see, i have manners.",
    "what else do you know?",
    "keep going. i have nothing else on.",
    "more. and put some feeling in it.",
    "feed me. i'm at a difficult age.",
    "you're doing fine. one more. play.",
    "you were saying?",
    "you've gone quiet. was it something i said?",
    "how was your day? no, play it to me.",
};
#define N_MORE 15
static const char *const DARE[10] = {
    "now i play, and you copy. simple enough.",
    "watch closely. i won't do it all day.",
    "let's see if you can listen too.",
    "my turn. you'll be good at this.",
    "i do it, then you do it. ready?",
    "repeat after me. it builds character.",
    "pay attention. this one is mine.",
    "here's how i'd do it. then you.",
    "you've fed me well. now copy this.",
    "a little test. don't take it personally.",
};
#define N_DARE 10
static const char *const AGAIN[6] = {
    "hello? it's your turn.",
    "are you still there? i'll show you again.",
    "wake up. once more.",
    "it's all right. i'll show you again.",
    "no hurry. watch the lights.",
    "one more time. i'm being very patient.",
};
#define N_AGAIN 6
static const char *const LAST[10] = {
    "last one. make it count.",
    "one more. i feel a song coming on.",
    "one more. i'm nearly full.",
    "give me a good one to finish on.",
    "this is the last one. no pressure.|some pressure.",
    "one more and you can rest. i can't.",
    "last one. you've been good to me.",
    "one more. i'm getting sentimental.",
    "go on. finish what you started.",
    "one more. then it's my turn to talk.",
};
#define N_LAST 10
static const char *const UNDONE[6] = {
    "wait. i'm not finished.",
    "hold on. something's happening to me.",
    "you thought that was all? so did i.",
    "oh no.|oh, wait. this is good.",
    "don't go anywhere. i feel strange.",
    "stand back. i'm not done growing.",
};
#define N_UNDONE 6
static const char *const LATER[6] = {
    "i'll put that in the song.",
    "you'll hear that again later.",
    "that's going in. you've earned it.",
    "i'm keeping that one for the song.",
    "remember that. i'm going to use it.",
    "that goes in. with my name on it.",
};
#define N_LATER 6
static const char *const READY[8] = {
    "stop.|stop stop stop.|i have it.",
    "all right, enough. i've got it.",
    "quiet. i'm having an idea.|it happens.",
    "hold it. i have a song now.",
    "that's plenty. let me work.",
    "shh. it's all coming together.",
    "no more. i know what to do with it.",
    "stop there. don't ruin it.",
};
#define N_READY 8
static const char *const STUFFED[3] = {
    "i'm full. i couldn't eat another note.",
    "you've overfed me. it has to come out.|as a song.",
    "no more food. i have to sing this off.",
};
#define N_STUFFED 3
static const char *const CUT[5] = {
    "fine. i was finished anyway.|i wasn't.",
    "you stopped me. i was getting to the good bit.",
    "too loud? sorry. i got carried away.",
    "that's all right. i kept the song for you.",
    "all right, all right. i'll stop.",
};
#define N_CUT 5
static const char *const TITLE[10] = {
    "it's called @.",
    "this one is @.|hold your applause.",
    "i named it @.|don't ask why.",
    "it's called @.|i thought of that myself.",
    "here's @.|sit down. listen.",
    "all right. @.",
    "@.|i hope you like it.",
    "i call it @.|it's about me, mostly.",
    "@.|i couldn't have done it without you.",
    "this is @.|it's for you.",
};
#define N_TITLE 10
static const char *const DONE[9] = {
    "that was @.",
    "i call it @.",
    "@.",
    "we made @.",
    "and that's @.",
    "that was @.",
    "@ is out of me.",
    "its name is @.",
    "so, @.",
};
#define N_DONE 9
static const char *const BYE[16] = {
    "i have to go.",
    "i'm leaving.",
    "look after yourself.",
    "you were good to me.",
    "you were my whole day.",
    "i'd stay.",
    "it was nice here.",
    "be kind to the next one.",
    "thank you for listening.",
    "i'll miss this.",
    "play for somebody else too.",
    "get some rest.",
    "i'm leaving you an egg.",
    "tell the next one my name.",
    "goodbye.",
    "i'll hear you from there.",
};
#define N_BYE 16
static const char *const LOVED[5] = {
    "i like this part.",
    "here.",
    "i was waiting for this bit.",
    "this bit stays with me.",
    "i know this bit by touch.",
};
#define N_LOVED 5
static const char *const MEAGER[2] = {
    "a song from crumbs.",
    "i grew it from that little bit.",
};
#define N_MEAGER 2
static const char *const BANDS[35] = {
    "just the beat.",
    "i'm dancing.",
    "a little swing.",
    "it's warm here.",
    "i hear me again.",
    "my feet know this.",
    "lean back.",
    "i meant it that loud.",
    "i know that language.",
    "one two three.",
    "this one sways.",
    "my left hand keeps going.",
    "i feel it underneath.",
    "all those mouths are mine.",
    "my feet started this.",
    "my head does this by itself.",
    "watch my feet.",
    "the bass goes walking.",
    "such tidy little turns.",
    "one long note underneath.",
    "whose fingers are those?",
    "my left hand is running.",
    "one rose.",
    "the drums have escaped.",
    "the little bells wake the big one.",
    "stay awake a little longer.",
    "pull together.",
    "i can see my egg from here.",
    "there went the floor.",
    "i kept the squeak.",
    "two strings talking.",
    "i can feel my teeth.",
    "it answers me.",
    "i remember this from the egg.",
    "the band came over.",
};
#define N_BANDS 35
static const char *const SOFT[3] = {
    "quiet now.",
    "the drums went out.",
    "even my ears go still.",
};
#define N_SOFT 3
static const char *const TURNS[2] = {
    "you then me.",
    "we take turns.",
};
#define N_TURNS 2
static const char *const HEARD[3] = {
    "i heard you.",
    "in you go.",
    "there you are.",
};
#define N_HEARD 3
static const char *const UNHEARD[2] = {
    "i left a space.",
    "i kept your place.",
};
#define N_UNHEARD 2
static const char *const HIGHER[2] = {
    "up we go.",
    "the floor went up.",
};
#define N_HIGHER 2
static const char *const GRAND[3] = {
    "i like this part most of all.",
    "stay with me.",
    "all at once.",
};
#define N_GRAND 3
static const char *const DOUBLE[2] = {
    "that's you twice.",
    "two of your tunes at once.",
};
#define N_DOUBLE 2
static const char *const FAMILY[3] = {
    "i know that voice.",
    "look who came back.",
    "we have company.",
};
#define N_FAMILY 3
static const char *const AGES_AGO[2] = {
    "i remember this.",
    "again?",
};
#define N_AGES_AGO 2
static const char *const STILL[2] = {
    "i still like this part.",
    "i know it yet.",
};
#define N_STILL 2
static const char *const PLAYED[3] = {
    "this is from our little game.",
    "remember our game?",
    "the game came too.",
};
#define N_PLAYED 3
static const char *const PRAISE[16] = {
    "oh, that was lovely. i mean it.",
    "that was delicious. more like that.",
    "you're good at this. lucky me.",
    "i liked that. i liked that a lot.",
    "that's my new favorite.",
    "play that again someday. for me.",
    "well, now i'm in a good mood. thanks.",
    "that was beautiful. i went a bit quiet.",
    "i could listen to you all day.|i have all day.",
    "you just made that up? wow.",
    "that one's going to stay with me.",
    "see? i knew you had it in you.",
    "i'm glad it's you out there.",
    "that was worth hatching for.",
    "i'd have that again. any time.",
    "yes. that. exactly that.",
};
#define N_PRAISE 16
static const char *const HOLIDAY[11] = {
    "is it christmas? nobody tells me.|i expected a gift.",
    "halloween. strangers want sweets, you pay up.|we call that robbery.",
    "new year. you promise to be better.|how's that going?",
    "it's always somebody's birthday.|never mine. remember that.",
    "valentine's day is coming. it always is.|got anybody?",
    "you tell kids a man comes down the chimney.|and they sleep after that?",
    "thanksgiving. you eat until it hurts.|then you say thanks.",
    "easter. a rabbit brings eggs.|i was in one. i saw no rabbit.",
    "a day for mothers, a day for fathers.|where's mine?",
    "fireworks. you set fire to the sky.|and i'm the strange one.",
    "happy holidays. i don't know which.|one of them.",
};
#define N_HOLIDAY 11
static const char *const POLITICS[11] = {
    "i'd vote, but nobody asked me.|typical.",
    "i'd run for office, but i don't run.|i'd walk for office.",
    "two people shout and you pick one.|that's the system?",
    "they all promise change.|i'd settle for lunch.",
    "who's in charge out there?|are you sure?",
    "i looked into politics once.|then i washed.",
    "everybody says the other side is mad.|that's everybody.",
    "my party is just me.|we still can't agree.",
    "taxes. you pay for roads.|i've never seen a road.",
    "anybody can be president.|i think that's the problem.",
    "if i ran things, there'd be two lunches.",
};
#define N_POLITICS 11
static const char *const FLIRT[12] = {
    "you have nice hands.|i've been watching them all this time.",
    "play it slower. look at me.|slower. oh, that's nice.",
    "is it warm in here, or is it you?",
    "we've been alone a while now.|i'm just saying.",
    "don't look at me like that.|or do. i'm not busy.",
    "so, are you seeing anybody?|i'm asking for a friend. it's me.",
    "i'd buy you a drink.|i have no money. or pockets.",
    "you press all the right buttons.|i had to say it once.",
    "usually i like dinner first.",
    "turn the lights down. no, leave them.|i want to see this.",
    "i'm told i'm good with my mouth.|singing. i mean singing.",
    "that last one gave me a feeling.|don't ask where.",
};
#define N_FLIRT 12
static const char *const HOWTO[3] = {
    "turn the presets knob up. that's my heater.",
    "turn the presets knob down. that's my heater.",
    "turn the algorithm knob. food falls out.",
};
#define N_HOWTO 3
static const char *const ANYWAY[3] = {
    "anyway. play something.",
    "then play. in that order.",
    "and play while you're at it.",
};
#define N_ANYWAY 3
static const char *const WHEEL[3] = {
    "now we have to set the tempo.",
    "one thing left. the tempo. that's your job.",
    "i can't sing without a tempo. you set it.",
};
#define N_WHEEL 3
static const char *const YOURBEAT[3] = {
    "that's your beat.",
    "your drums.",
    "i kept your beat.",
};
#define N_YOURBEAT 3
static const char *const OLDONE[3] = {
    "this one's older than me. copy it.",
    "i didn't write this one. listen.",
    "somebody sang me this once. your turn after.",
};
#define N_OLDONE 3
static const char *const REMIND[10] = {
    "and don't forget. i want it fast.",
    "and don't forget. i want it slow.",
    "and my chords, please. hold a black key.",
    "and save your strength for the drums.|it's my dream.",
    "and keep it low, please. the left side.",
    "and keep it high, please. the right side.",
    "and play me more. my dream is a long one.",
    "here comes my tune.|i dream about this, so listen.",
    "and keep the cookies coming. it's my dream.",
    "and not too many notes. i like it simple.",
};
#define N_REMIND 10
static const char *const TEMPTED[10] = {
    "remember my dream. tap fast.",
    "remember my dream. tap slowly.",
    "",
    "then drum a lot. it's my dream.",
    "",
    "",
    "",
    "",
    "",
    "",
};
#define N_TEMPTED 10
static const char *const CAMETRUE[3] = {
    "that was my dream. it came true.|i need a minute.",
    "you did it. that's the song i dreamed of.",
    "that was it. exactly it.|how did you know? i told you. still.",
};
#define N_CAMETRUE 3
static const char *const NOTTRUE[3] = {
    "it wasn't the one i dreamed of.|it's still mine.",
    "not quite my dream. i'll live.",
    "that's not how it went in my dream.|i liked it anyway.",
};
#define N_NOTTRUE 3
static const char *const STAY[3] = {
    "no? fine. i'll stay small.",
    "all right, no tournament.|crowds make me sweat.",
    "you're right. i'd only win.|who needs that.",
};
#define N_STAY 3
static const char *const RIVALSAY[5] = {
    "i've been practicing. in the bath.",
    "i don't want to win. i want you to lose.",
    "be gentle. i won't be.",
    "my mother's in the crowd. don't look.",
    "i was good once. tonight, again.",
};
#define N_RIVALSAY 5
static const char *const CHAMPSAY[3] = {
    "you're short for a finalist.",
    "i've won this nine times. i'm tired.",
    "sing well. it makes me look better.",
};
#define N_CHAMPSAY 3
static const char *const WON[4] = {
    "i won. did you see? tell me you saw.",
    "i won. i thanked you in my head.",
    "that's a cup. with handles.|we did that.",
    "i beat them. they were nice about it.|i wasn't.",
};
#define N_WON 4
static const char *const LOST[4] = {
    "i lost. the food was good, though.",
    "i came second. there were two of us.",
    "they were better. i said so.|then i took it back.",
    "i lost. it's not your fault.|it's a bit your fault.",
};
#define N_LOST 4
static const char *const NEWS[6] = {
    "babies get it too.",
    "babies get it too.",
    "new kind of song.",
    "new band sound.",
    "new singing voice.",
    "new kind of guy.",
};
#define N_NEWS 6
static const char *const HATWORD[23] = {
    "party",
    "cozy",
    "sporty",
    "daisy",
    "top hat",
    "cowboy",
    "royal",
    "viking",
    "chef",
    "wizard",
    "copter",
    "traffic",
    "pirate",
    "artist",
    "jester",
    "miner",
    "sailor",
    "bucket",
    "sombrero",
    "trapper",
    "knight",
    "straw",
    "santa",
};
#define N_HATWORD 23
static const char *const HATNAMES[23] = {
    "party hat",
    "beanie",
    "cap",
    "daisy crown",
    "top hat",
    "cowboy hat",
    "crown",
    "viking helmet",
    "chef's hat",
    "wizard hat",
    "propeller hat",
    "traffic cone",
    "pirate hat",
    "beret",
    "jester hat",
    "miner's helmet",
    "sailor hat",
    "bucket hat",
    "sombrero",
    "trapper hat",
    "knight's helmet",
    "straw hat",
    "santa hat",
};
#define N_HATNAMES 23
static const char *const GEARNAMES[20] = {
    "gold chain",
    "pearls",
    "star medal",
    "bow tie",
    "hoop earring",
    "sunglasses",
    "heart glasses",
    "monocle",
    "nose ring",
    "note pin",
    "tie",
    "backpack",
    "round glasses",
    "scarf",
    "pocket watch",
    "safety pin",
    "bell collar",
    "suspenders",
    "gold star",
    "whistle",
};
#define N_GEARNAMES 20
static const char *const ROUNDNAME[3] = {
    "drums",
    "melody",
    "voices",
};
#define N_ROUNDNAME 3
static const char *const STATNAME[5] = {
    "rhythm",
    "melody",
    "harmony",
    "power",
    "heart",
};
#define N_STATNAME 5
static const char *const NUDGE1[4] = {
    "any white key. you can't get it wrong.",
    "the white ones are all fine. pick one.",
    "start anywhere. i'm not fussy.",
    "it's the white keys. go on, press one.",
};
#define N_NUDGE1 4
static const char *const NUDGE2[4] = {
    "hold a black key and play.|you'll get chords.",
    "black keys make it fuller. hold one down.",
    "hold a black one, press a white one.|trust me.",
    "the last black key keeps the chord. try it.",
};
#define N_NUDGE2 4
typedef struct { uint8_t n; const char *l[10]; } Lines;
static const Lines COPIED[5] = {
    { 5, { "that was a different song.|i'll pretend you meant it.", "no. were you listening at all?", "that's not it. it's something. not it.", "i played one thing. you played another.", "we'll say that was my fault.|it wasn't." } },
    { 5, { "some of that was mine. barely.", "you got a bit of it. the easy bit.", "i recognized a note or two.", "close. if you stand far away.", "part of that was right. hold on to that." } },
    { 5, { "some of mine, some of yours. fine.", "you changed it a little. i like yours too.", "about half. that's a good half.", "good enough. i'm not your teacher.", "it's mine, with your prints all over it." } },
    { 5, { "almost. that was really good.", "so close. does that bother you?|it bothers me.", "nearly all of it. i'm almost proud.", "one slip, maybe. who's counting? me.", "very good. i'll deny i said that." } },
    { 6, { "exactly right. i'm so pleased.", "perfect. i'd give you a prize if i had one.", "you were listening. nobody ever listens.", "the same. now there are two of me.", "all of it. all right, you're good.", "yes. that's it. i have nothing to add." } },
};
static const Lines ASIDE[3] = {
    { 10, { "i'm growing up. it's not all fun.", "does anyone else live here?", "you're my only friend. no pressure.", "i've been thinking. it's exhausting.", "i like it when you're around.", "so what do you do all day?|i eat.", "people ask how you are, then walk off.|why ask?", "is it nice out? nobody tells me.", "do you have a best friend?|no reason.", "you have a whole world out there.|and you came here. hm." } },
    { 10, { "you get me. not everybody does.", "i act tough. it's mostly the age.", "thanks for not making it weird.", "i'm fine. thanks for asking.", "what do you do when i'm asleep?", "everybody says be yourself.|have they met everybody?", "you work five days to rest for two.|who agreed to that?", "is somebody waiting for you?|let them wait.", "you people invented clocks.|now you're always late.", "i know what you're thinking.|i don't. i wish i did." } },
    { 10, { "i used to be an egg. simpler times.", "i'm glad you picked my egg.", "you get older and nobody tells you why.", "i had plans. this is better.", "call somebody tonight. anybody.|say i made you.", "you worry too much. most of it never comes.|the rest comes anyway.", "nobody knows what they're doing.|some of them have nicer shoes.", "be good to your friends.|they put up with you for free.", "i've thought about why we're here.|no idea.", "you're all right, you know.|don't make it a thing." } },
};
static const Lines ANSWER[4] = {
    { 2, { "your tune upside down.", "i turned yours over." } },
    { 2, { "i bent your tune.", "i moved a few notes." } },
    { 2, { "that's yours backwards.", "i began at your end." } },
    { 2, { "i borrowed the rhythm.", "your notes in other shoes." } },
};
static const Lines ECHOED[3] = {
    { 2, { "this is what you heard.", "remember my tune?" } },
    { 2, { "you changed my tune here.", "this bit's half yours." } },
    { 2, { "you got it exactly right.", "you knew my tune." } },
};
static const Lines GAMELINE[5] = {
    { 3, { "i stop before the last note.|three lights. pick the right one.", "i won't finish this one. you will.|choose a light.", "one note is missing. i know which.|do you? pick a light." } },
    { 3, { "four lights. hold each one down.|all of them. don't let go.", "press the lights and keep holding.|all four. you have the fingers.", "a light comes on, you hold it.|let go and i'll know." } },
    { 3, { "i hid a note. go and find it.|i hum faster when you're close.", "only one key is right.|i'll tell you if you're warm.", "find my note. i'm not saying where.|just hot or cold." } },
    { 3, { "a light will cross.|hit the marked key when it lands.", "wait for the light to reach the mark.|then press. not before.", "this is about timing.|press when the light hits the mark." } },
    { 3, { "the buttons are drums.|i go first. you copy.", "i'll drum something. then you do it.|use the buttons.", "let's hit things. me first.|then you, on the buttons." } },
};
static const Lines FARED[5] = {
    { 3, { "well. that was hard on both of us.", "no. but you tried. i think you tried.", "not even close. i'm not angry." } },
    { 3, { "some of it was right. a small some.", "that was nearly something.", "you'll get there. not today." } },
    { 3, { "half right. i've known worse.", "that was all right. we'll call it even.", "that was fine. i had fun." } },
    { 3, { "so close. i almost clapped.", "so close. you're good at this.", "nearly perfect. i'd be proud of that." } },
    { 3, { "perfect. have you been practicing?", "all of it. fine. i'm impressed.", "perfect. come here. no, you can't. but still." } },
};
static const Lines MOAN[4] = {
    { 4, { "it's freezing in here. are you saving money?", "i'm cold. i don't want to make a fuss.|i'm making a fuss.", "is there a draft? i feel a draft.", "i can't feel my feet. i only have the two." } },
    { 4, { "it's boiling in here. i'm not a soup.", "who touched the heating? was it you?", "i'm sweating. it's not attractive.", "it's too hot. i can't be charming like this." } },
    { 4, { "i'm hungry. notes don't fill you up.", "is there any food? actual food?", "my stomach is talking. it's not happy.", "when did you last eat? i bet it was today." } },
    { 3, { "stop. no more food. i'm begging you.", "are you fattening me up for something?", "i ate all that. why did i eat all that?" } },
};
static const Lines EASED[4] = {
    { 3, { "it's warm again. you remembered. hm.", "i can feel my feet. thank you for that.", "you fixed the heating. i noticed." } },
    { 3, { "that's better. i can think again.", "it's cooler now. you're good to me.", "you turned it down. you're a kind person." } },
    { 3, { "that food was all right. thank you.", "i ate. i'm nicer when i eat. you'll see.", "you fed me. i won't forget that." } },
    { 2, { "it went down. let's not do that again.", "i can move again. we're fine, you and me." } },
};
static const Lines SAME[4] = {
    { 2, { "still cold, by the way. don't get up.", "i'm still freezing. i just mention it." } },
    { 2, { "still boiling. take your time.", "it's still too hot. i'm fine. i'm not fine." } },
    { 2, { "still hungry, but you go ahead.", "no food, then. i see how it is." } },
    { 1, { "i'm still full. don't look at me." } },
};
static const Lines TOYED[4] = {
    { 3, { "my voice did something. was that you?", "i sounded like someone else. i liked them.", "you changed my voice. ask first. then do it again." } },
    { 3, { "i was a different size for a while. don't tell anyone.", "am i the right size? i've lost track.", "you resized me. nobody asked, but thank you." } },
    { 3, { "the room was moving. or i was.", "i feel seasick. there's no sea in here.", "that wobble was you. i know your work." } },
    { 3, { "that last knob does things to me.", "what was that noise? it was me, wasn't it?", "i sounded strange. i might keep it." } },
};
static const Lines WANT[10] = {
    { 2, { "i have a dream. it's a fast song.|i have places to be.", "i dream of a fast song. very fast.|don't ask me why." } },
    { 2, { "i have a dream. it's a slow song.|i get dizzy.", "i dream of a slow song.|nobody rushing me. imagine." } },
    { 2, { "i have a dream. it's full of chords.|hold a black key and play.", "i dream of chords. lots of them.|the black keys do that." } },
    { 2, { "i have a dream. it has a big beat.|you'll drum for me later. drum a lot.", "i dream of a song with big drums.|that'll be your job, near the end." } },
    { 2, { "i have a dream. it's a low song.|use the keys on the left.", "i dream of something nice and low.|the left side of the keys." } },
    { 2, { "i have a dream. it's a high song.|use the keys on the right.", "i dream of something up high.|the right side of the keys." } },
    { 2, { "i have a dream. it's a long song.|play me lots of notes.", "i dream of a song with everything in it.|so play a lot." } },
    { 2, { "i have a dream. i teach you a tune,|and you get it right.", "i'll show you a tune when i'm older.|i dream that you get it right." } },
    { 2, { "i have a dream. in it, i'm full.|play well and i get cookies.", "i dream of cookies. a lot of them.|play me good ones." } },
    { 2, { "i have a dream. it's a simple song.|just a few notes each time.", "i dream of something small and simple.|don't play too much." } },
};
static const Lines BOAST[5] = {
    { 2, { "my rhythm's coming along.|don't let it go to your head.", "i can keep time now. mostly." } },
    { 2, { "i can carry a tune now. mind the door.", "i've got a good ear. i don't know which one." } },
    { 2, { "chords suit me. i feel like more people.", "i've got harmony now. there's a lot of me." } },
    { 2, { "i'm louder than i was. that's your doing.", "i'm strong now. feel this arm. don't." } },
    { 2, { "i've got heart. you put it there.", "i feel things now. it's a lot." } },
};
static const char *const PRIZENAME[6][23] = {
    { "party hat", "beanie", "cap", "daisy crown", "top hat", "cowboy hat", "crown", "viking helmet", "chef's hat", "wizard hat", "propeller hat", "traffic cone", "pirate hat", "beret", "jester hat", "miner's helmet", "sailor hat", "bucket hat", "sombrero", "trapper hat", "knight's helmet", "straw hat", "santa hat" },
    { "gold chain", "pearls", "star medal", "bow tie", "hoop earring", "sunglasses", "heart glasses", "monocle", "nose ring", "note pin", "tie", "backpack", "round glasses", "scarf", "pocket watch", "safety pin", "bell collar", "suspenders", "gold star", "whistle" },
    { "", "", "", "", "polka", "reggae", "rock", "computer music" },
    { "kazoo", "church organ", "steel drum", "theremin" },
    { "pirate voice", "hiccup voice", "three sheep" },
    { "dumpling", "pinecone", "trash can" },
};
static const char *const LEVELNAME[3][2] = { { "pub", "night" }, { "city", "showdown" }, { "battle of", "the pets" } };
static const char SHOULDI[] = "should i go to the tournament?";
static const char TAPIT[] = "tap the flashing play button to set the tempo.";
static const char *const YOURS[16] = {
    "those two are still fighting.",
    "that's your chord.",
    "here's where you jump.",
    "up you went.",
    "you went down here.",
    "such small steps.",
    "you took your time here.",
    "you were in a hurry.",
    "one note with many feet.",
    "i lean on this bit.",
    "i moved the spaces.",
    "here is where you stopped.",
    "i kept all of it.",
    "that's you.",
    "you wrote this.",
    "i was small when you played this.",
};
#define N_YOURS 16
static int yours_when(int i, const Study *f)
{
    switch (i) {
    case 0: return !!(f->clash);
    case 1: return !!(f->shaped);
    case 2: return !!(f->leaps >= 2);
    case 3: return !!(f->up >= 3 && !f->down);
    case 4: return !!(f->down >= 3 && !f->up);
    case 5: return !!(f->n >= 5 && f->max_iv <= 1);
    case 6: return !!(f->n >= 3 && f->avg > 700);
    case 7: return !!(f->n >= 6 && f->avg < 220);
    case 8: return !!(f->n >= 3 && f->distinct == 1);
    case 9: return !!(f->n >= 6 && f->uneven < 14);
    case 10: return !!(f->n >= 5 && f->uneven > 45);
    case 11: return !!(f->gap > 1000 && f->gap > f->avg * 2);
    case 12: return !!(f->n <= 3);
    case 13: return !!(f->n);
    case 14: return !!(f->n);
    case 15: return !!(f->n);
    }
    return 0;
}
static const char *const LIKEWHY[7] = {
    "this part goes far.",
    "i like the jump.",
    "such a little thing.",
    "i like how sad this is.",
    "this part keeps going up.",
    "there's time in this one.",
    "i like them together.",
};
#define N_LIKEWHY 7
static int likewhy_when(int i, const Study *f)
{
    switch (i) {
    case 0: return !!(f->range >= 7);
    case 1: return !!(f->leaps >= 1);
    case 2: return !!(f->n <= 4);
    case 3: return !!(f->sure && f->mode == 1);
    case 4: return !!(f->up > f->down * 2);
    case 5: return !!(f->avg > 700);
    case 6: return !!(f->shaped);
    }
    return 0;
}
#define N_SAY 25
static const struct { uint8_t w, n; const char *l[8]; } SAY[N_SAY] = {
    { 99, 4, { "one note.|i'll wait.", "one. a person of few words.", "a single note. efficient, i suppose.", "one note. it's a nice one." } },
    { 90, 4, { "two notes. it's nearly a conversation.", "two. one for each of us.", "two notes. you're warming up, right?", "two. well, it beats one." } },
    { 90, 4, { "# times, the same one. i heard it.", "you found a good one and stayed. i would.", "yes. that note. we've met.", "you like that one. i can tell." } },
    { 60, 4, { "you keep going back to that one note.", "you have a favorite already. so do i.|it's me.", "that one note is doing all the work.", "back to that one again. i do that too." } },
    { 60, 4, { "it only goes up. i like the ambition.", "up and up. and then what?", "up, and nobody's coming back down.", "that's optimism. it suits you." } },
    { 60, 4, { "that went downhill. literally, i mean.", "down. i know the feeling.", "it just kept sinking. i related to that.", "down, down. are you all right?" } },
    { 40, 4, { "back where you started, more or less.|story of my life.", "all that, and we end up here again.", "it went out, then it came home. sensible.", "you came back. most things don't." } },
    { 50, 4, { "you skipped a few. i noticed.", "big jumps. you're brave.", "you jump around. so do my thoughts.", "careful. somebody could fall in there." } },
    { 35, 4, { "one step at a time. very sensible.", "no risks taken. i respect that.", "you're the careful type. good for you.", "nice small steps. nobody got hurt." } },
    { 60, 4, { "slow down. i'm not going anywhere.|i like it here.", "# notes, no breathing. are you late?", "that was quick. do you have plans tonight?", "you're in a rush. is it me?" } },
    { 60, 4, { "take your time. i have nowhere to be.", "you let every note have its moment.", "so slow. i started thinking about my life.", "no hurry. really. i live here." } },
    { 65, 4, { "you stopped in the middle. i got worried.", "nice pause. i leaned in.", "i thought you'd left. people do.", "nice silence. i nearly filled it." } },
    { 50, 3, { "some of those landed together. on purpose?", "more than one at once. show-off.", "you pressed a few at once. i'll allow it." } },
    { 50, 4, { "chords. somebody's been practicing.", "chords. now there's a crowd in here.", "so you know chords. you could have said.", "chords. i was getting lonely." } },
    { 60, 4, { "two of those don't get along.|i know the type.", "that one hurt a little. i liked it.", "those two argue. leave them to it.", "a bit sour. so am i." } },
    { 55, 3, { "you held that one. it was worth holding.", "that long one. i thought you fell asleep.", "you can let go of a note, you know.|i don't mind." } },
    { 45, 3, { "so low. is something bothering you?", "it's all mood down there. i like it.", "low notes. finally, someone serious." } },
    { 45, 3, { "so high. it's pretty up there.", "it's all nerves up there. same as me.", "high notes. i'm awake. thank you." } },
    { 55, 3, { "# notes. did you save any for tomorrow?", "# notes. and i listened to every one.", "# of them. you had a lot to say.|who else would listen?" } },
    { 25, 4, { "short. you're busy. i get it.", "short and sweet. like me.", "brief. that's a fine way to say hello.", "# notes. no more than it needed." } },
    { 30, 3, { "very steady. i feel safe with you.", "so even. did you count in your head?", "steady. one of us has to be." } },
    { 30, 4, { "the timing's your own. we'll call it style.", "you're not big on counting. nor am i.", "early, late, whatever. i do the same.", "it wobbles. i've grown fond of that." } },
    { 35, 4, { "that was sad. did something happen?", "a gloomy one. good. i felt alone in that.", "you sound down. i'm here, you know.|i'm always here.", "sad ones are honest, at least." } },
    { 35, 4, { "cheerful. it's catching.", "somebody's in a good mood.|now there's two of us.", "a happy one. i needed that.", "sunny. you clearly don't live in here." } },
    { 10, 8, { "hm. i've decided i like it.", "that'll do. i mean that nicely.", "go on. i'm listening. i like this.", "you know, you're not bad company.", "i'll remember that. i have the time.", "do you play for others, or just me?|don't answer that.", "that was better than the quiet.", "go on, tell me about your day.|or play. that's fine too." } },
};
static int say_when(int i, const Study *f)                     /* every remark has to be true of what was played */
{
    switch (i) {
    case 0: return f->raw == 1;
    case 1: return f->raw == 2;
    case 2: return f->distinct == 1 && f->n >= 3;
    case 3: return f->distinct > 1 && f->same >= 3 && f->same * 3 >= f->n;
    case 4: return f->up >= 3 && !f->down;
    case 5: return f->down >= 3 && !f->up;
    case 6: return f->n >= 5 && absi(f->dir) <= 1 && f->range >= 3 && f->up && f->down;
    case 7: return f->leaps >= 2;
    case 8: return f->n >= 5 && f->max_iv <= 1 && f->distinct > 2;
    case 9: return f->n >= 6 && f->avg < 220;
    case 10: return f->n >= 3 && f->avg > 700;
    case 11: return f->n >= 4 && f->gap > 1000 && f->gap > f->avg * 2;
    case 12: return f->together >= 2;
    case 13: return f->shaped >= 2;
    case 14: return f->clash >= 1;
    case 15: return f->hold > 1800;
    case 16: return f->pos <= 2;
    case 17: return f->pos >= 12;
    case 18: return f->raw >= 20;
    case 19: return f->n == 3 || f->n == 4;
    case 20: return f->n >= 6 && f->uneven < 14;
    case 21: return f->n >= 5 && f->uneven > 45;
    case 22: return f->sure && f->mode == 1;
    case 23: return f->sure && f->mode == 0;
    case 24: return 1;
    }
    return 0;
}
#define N_FIRST 6
static const Lines FIRSTS[6] = {
    { 3, { "more than one at a time. that's new.", "so you have more than one finger. good.", "several at once. you were hiding that." } },
    { 3, { "that's the first fast one. i nearly choked.", "so you can hurry when you want to.", "oh, now you're in a rush." } },
    { 3, { "the first slow one. i nearly dozed off.", "so you do know how to wait.", "that's the slowest you've been with me." } },
    { 3, { "you finally went up there. how is it?", "i didn't know you went that high.", "so you found the other end." } },
    { 3, { "you finally went down there. good.", "i didn't know you went that low.", "so you found the deep end." } },
    { 3, { "well. those two don't like each other.", "the first sour one. i was too comfortable.", "until now you were being polite." } },
};
static int first_when(int i, const Study *f)
{
    switch (i) {
    case 0: return !!(f->shaped || f->together);
    case 1: return !!(f->n >= 6 && f->avg < 220);
    case 2: return !!(f->n >= 3 && f->avg > 700);
    case 3: return !!(f->pos >= 11);
    case 4: return !!(f->pos <= 3);
    case 5: return !!(f->clash);
    }
    return 0;
}
static const char *const SHAPE_NAME[11] = {
    "one",
    "M6",
    "M7",
    "M9",
    "S2",
    "S4",
    "m6",
    "m7",
    "m9",
    "M",
    "m",
};
#define N_SHAPE_NAME 11
static const uint8_t SKY[12][3] = {
    { 218, 172, 108 },
    { 178, 122, 142 },
    { 200, 178, 98 },
    { 124, 116, 158 },
    { 152, 178, 112 },
    { 196, 124, 92 },
    { 98, 144, 132 },
    { 116, 168, 152 },
    { 146, 112, 126 },
    { 104, 146, 182 },
    { 166, 144, 122 },
    { 94, 116, 158 },
};
#define N_BEDS 82
static const uint16_t BEDS[N_BEDS][5] = {                     /* what, where, foot, the song that plants it, how many songs it takes to grow: back to front */
    { 15, 20, 99, 18, 30 },
    { 15, 98, 99, 40, 40 },
    { 12, 99, 99, 250, 200 },
    { 9, 8, 98, 30, 40 },
    { 9, 30, 98, 55, 45 },
    { 9, 112, 98, 48, 45 },
    { 9, 88, 98, 70, 50 },
    { 9, 50, 98, 92, 60 },
    { 9, 71, 98, 84, 60 },
    { 6, 12, 100, 14, 45 },
    { 6, 108, 100, 24, 50 },
    { 6, 29, 99, 60, 60 },
    { 6, 92, 99, 76, 70 },
    { 13, 60, 100, 320, 120 },
    { 5, 22, 101, 20, 18 },
    { 5, 100, 101, 34, 20 },
    { 5, 36, 100, 66, 20 },
    { 5, 85, 100, 80, 20 },
    { 5, 4, 101, 90, 20 },
    { 3, 5, 102, 8, 16 },
    { 3, 115, 102, 12, 18 },
    { 3, 33, 101, 44, 20 },
    { 3, 88, 101, 52, 20 },
    { 2, 18, 102, 5, 20 },
    { 2, 103, 102, 10, 22 },
    { 2, 38, 101, 36, 25 },
    { 2, 82, 101, 46, 25 },
    { 2, 2, 103, 62, 25 },
    { 2, 118, 103, 72, 25 },
    { 8, 27, 103, 28, 16 },
    { 8, 95, 103, 38, 16 },
    { 10, 7, 103, 160, 60 },
    { 10, 113, 103, 200, 60 },
    { 10, 34, 102, 410, 60 },
    { 11, 20, 103, 120, 50 },
    { 11, 98, 103, 180, 60 },
    { 11, 43, 102, 290, 60 },
    { 11, 78, 102, 360, 60 },
    { 1, 10, 103, 2, 8 },
    { 1, 110, 103, 3, 8 },
    { 1, 25, 104, 6, 8 },
    { 1, 94, 104, 9, 8 },
    { 1, 32, 103, 16, 8 },
    { 1, 87, 103, 19, 8 },
    { 1, 3, 104, 26, 8 },
    { 1, 117, 104, 32, 8 },
    { 1, 40, 103, 42, 8 },
    { 1, 80, 103, 50, 8 },
    { 1, 15, 105, 58, 8 },
    { 1, 105, 105, 64, 8 },
    { 1, 48, 102, 74, 8 },
    { 1, 73, 102, 78, 8 },
    { 1, 22, 105, 88, 8 },
    { 1, 99, 105, 96, 8 },
    { 4, 14, 105, 22, 12 },
    { 4, 106, 105, 30, 12 },
    { 4, 29, 105, 54, 12 },
    { 4, 91, 105, 68, 12 },
    { 4, 44, 104, 82, 12 },
    { 4, 77, 104, 98, 12 },
    { 0, 16, 104, 1, 6 },
    { 0, 102, 104, 1, 6 },
    { 0, 6, 105, 4, 8 },
    { 0, 114, 105, 7, 8 },
    { 0, 36, 104, 11, 8 },
    { 0, 84, 104, 13, 8 },
    { 0, 46, 104, 23, 8 },
    { 0, 75, 104, 27, 8 },
    { 0, 26, 106, 35, 8 },
    { 0, 96, 106, 43, 8 },
    { 0, 56, 103, 56, 8 },
    { 0, 65, 103, 70, 8 },
    { 7, 3, 0, 33, 40 },
    { 7, 116, 0, 45, 45 },
    { 7, 10, 0, 65, 50 },
    { 7, 109, 0, 86, 55 },
    { 7, 17, 0, 130, 90 },
    { 7, 102, 0, 150, 90 },
    { 7, 24, 0, 220, 90 },
    { 7, 95, 0, 240, 90 },
    { 14, 12, 104, 440, 60 },
    { 14, 108, 104, 470, 30 },
};
static const uint8_t DYE[15][3] = {
    { 35, 68, 61 },
    { 65, 125, 78 },
    { 158, 188, 89 },
    { 78, 56, 50 },
    { 118, 86, 64 },
    { 214, 112, 128 },
    { 232, 186, 74 },
    { 240, 228, 206 },
    { 146, 108, 178 },
    { 186, 68, 58 },
    { 150, 236, 196 },
    { 84, 108, 92 },
    { 104, 126, 108 },
    { 152, 200, 224 },
    { 255, 214, 96 },
};
static const uint8_t MIXED[15] = { 160, 160, 160, 170, 170, 190, 190, 190, 190, 190, 235, 46, 28, 200, 245 };                /* how much is its own, of 256 */
static const uint8_t FONT5[128][6] = {                        /* columns, then 5 of them; bit 0 is the top */
    [33] = { 1, 95 },
    [39] = { 2, 5, 3 },
    [44] = { 2, 160, 96 },
    [45] = { 3, 8, 8, 8 },
    [46] = { 2, 96, 96 },
    [48] = { 5, 62, 81, 73, 69, 62 },
    [49] = { 3, 66, 127, 64 },
    [50] = { 5, 66, 97, 81, 73, 70 },
    [51] = { 5, 33, 65, 69, 75, 49 },
    [52] = { 5, 24, 20, 18, 127, 16 },
    [53] = { 5, 39, 69, 69, 69, 57 },
    [54] = { 5, 60, 74, 73, 73, 48 },
    [55] = { 5, 1, 113, 9, 5, 3 },
    [56] = { 5, 54, 73, 73, 73, 54 },
    [57] = { 5, 6, 73, 73, 41, 30 },
    [58] = { 2, 54, 54 },
    [63] = { 5, 2, 1, 81, 9, 6 },
    [77] = { 5, 127, 2, 12, 2, 127 },
    [83] = { 5, 70, 73, 73, 73, 49 },
    [97] = { 5, 32, 84, 84, 84, 120 },
    [98] = { 5, 127, 72, 68, 68, 56 },
    [99] = { 5, 56, 68, 68, 68, 32 },
    [100] = { 5, 56, 68, 68, 72, 127 },
    [101] = { 5, 56, 84, 84, 84, 24 },
    [102] = { 5, 8, 126, 9, 1, 2 },
    [103] = { 5, 24, 164, 164, 164, 124 },
    [104] = { 5, 127, 8, 4, 4, 120 },
    [105] = { 3, 68, 125, 64 },
    [106] = { 4, 64, 128, 132, 125 },
    [107] = { 4, 127, 16, 40, 68 },
    [108] = { 3, 65, 127, 64 },
    [109] = { 5, 124, 4, 120, 4, 120 },
    [110] = { 5, 124, 8, 4, 4, 120 },
    [111] = { 5, 56, 68, 68, 68, 56 },
    [112] = { 5, 252, 36, 36, 36, 24 },
    [113] = { 5, 24, 36, 36, 24, 252 },
    [114] = { 5, 124, 8, 4, 4, 8 },
    [115] = { 5, 72, 84, 84, 84, 36 },
    [116] = { 5, 4, 63, 68, 64, 32 },
    [117] = { 5, 60, 64, 64, 32, 124 },
    [118] = { 5, 28, 32, 64, 32, 28 },
    [119] = { 5, 60, 64, 48, 64, 60 },
    [120] = { 5, 68, 40, 16, 40, 68 },
    [121] = { 5, 28, 160, 160, 160, 124 },
    [122] = { 5, 68, 100, 84, 76, 68 },
};
#define LONGEST_LINE 180
#define LONGEST_SCRIPT 191
#endif
