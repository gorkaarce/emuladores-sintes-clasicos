#pragma once
// Presets de fábrica.
// Voces: "vN=algo modo vcf  tune decay p1 p2 cutoff drive send level" (algo/modo 0-2, vcf 0 LP 1 BP 2 HP)
// Patrones: '.' nada, 'x' golpe, 'X' acento, '2'-'5' redoble, 'p' 50 %, 'q' 25 %, 'o' 1 de cada 2 vueltas, 't' 3 de cada 4
// La longitud de cada pista es la del texto. Otros: spN (velocidad 0-8, 4 = x1), drN (dirección), shN (shuffle 0-15)
struct TPreset { const char* name; const char* p; const char* pat[5]; };

static const TPreset PRESETS[] = {
    { "Trueno", "bpm=128 g=1 dTime=.42 dFb=.35 fxRet=.45 cThr=.55 cRatio=.35 cGain=.15 mDrive=.12 mVol=.64 lRate=.3 lDepth=0 "
      "v1=0 1 0 .30 .52 .15 .46 1 .18 0 .86 v2=1 0 0 .36 .38 .55 .28 .85 0 .25 .6 v3=0 1 0 .46 .36 .55 .55 1 .1 .12 .72 v4=1 0 2 .5 .30 0 0 .1 0 .05 .58 v5=0 0 0 .5 .6 0 0 1 0 .2 .7",
      { "X...x...X...x...", "......x.....x..x", "....X.......X...", "x.X.x.X.x.X.x.Xx", "................" } },
    { "Tormenta lenta", "bpm=72 g=0 dTime=.62 dFb=.62 dVint=1 fxRet=.6 cThr=.7 cRatio=.3 mDrive=0 mVol=.7 lRate=.12 lDepth=.45 lVoice=0 lDest=4 lWave=0 "
      "v1=2 0 0 .18 1 .3 .1 .42 .25 .2 .62 v2=2 1 1 .42 .62 .3 .2 .55 0 .5 .5 v3=2 1 0 .38 .7 .45 .25 .8 0 .55 .55 v4=0 2 1 .55 .7 .2 .45 .6 0 .6 .35 v5=0 2 0 .5 .8 .2 .5 .8 0 .5 .6",
      { "................", "x.......o.......", "x..x..x..x..x...", "....x.......q...", "................" } },
    { "Acido roto", "bpm=136 g=4 dTime=.3 dFb=.45 fxRet=.35 cThr=.5 cRatio=.45 cGain=.2 mDrive=.25 mVol=.64 "
      "v1=0 2 0 .32 .45 .4 .5 1 .35 0 .85 v2=2 0 0 .5 .3 .62 .45 .8 .3 .3 .55 v3=1 2 1 .55 .3 .3 .5 .7 .2 .2 .6 v4=0 1 2 .6 .22 .6 .1 .35 .15 .1 .55 v5=1 0 0 .5 .5 0 0 1 .2 .25 .7",
      { "X..x..X...x.p.", "..x.3..x.x.", "....X..q....Xx..", "x3xpx.x2xpx.x5", "x.x.x.x.x.x.x.x." } },
    { "Granizo", "bpm=124 g=2 dTime=.25 dFb=.25 fxRet=.3 cThr=.55 cRatio=.4 mDrive=.1 mVol=.72 "
      "v1=0 0 0 .28 .5 .1 .42 1 .1 0 .85 v2=1 2 0 .55 .25 .7 .2 .9 0 .2 .45 v3=1 0 1 .5 .35 .35 .3 .62 .1 .25 .7 v4=1 1 2 .55 .45 .25 0 .15 0 .1 .55 v5=0 0 0 .5 .6 0 0 1 0 .1 .7",
      { "X.......X.......", "...x......x..x..", "....X.......X..x", "x.x.x.x.x.x.x.x2", "................" } },
    { "Dron de hierro", "bpm=90 g=0 dTime=.55 dFb=.7 dVint=1 fxRet=.5 cThr=.4 cRatio=.6 cRel=.7 cGain=.25 mDrive=.35 mVol=.62 lRate=.2 lDepth=.5 lVoice=1 lDest=2 lWave=2 "
      "v1=1 2 0 .2 1 .6 .1 .35 .55 .2 .55 v2=2 2 1 .3 1 .75 .2 .45 .4 .35 .45 v3=0 0 0 .3 .55 .3 .3 .9 .5 .2 .8 v4=1 2 2 .4 .6 .55 .1 .3 .3 .4 .4 v5=0 0 0 .5 .6 0 0 1 0 .2 .6",
      { "................", "................", "x.....x...x.....", "..x...q...x...p.", "................" } },
    { "Euclides", "bpm=118 g=3 dTime=.4 dFb=.4 fxRet=.4 cThr=.55 cRatio=.35 mDrive=.1 mVol=.72 "
      "v1=0 1 0 .3 .45 .2 .45 1 .1 0 .85 v2=1 1 0 .4 .32 .5 .3 .8 0 .3 .55 v3=2 0 0 .45 .4 .5 .3 .9 0 .3 .6 v4=0 0 2 .6 .2 .4 .05 .4 0 .1 .5 v5=0 0 0 .5 .5 0 0 1 0 .2 .65",
      { "X...x...X...x...", "x..x..x..x..", "x.x..x.", "x.xx.", "x..x...x." } },
    { "Trozos", "bpm=96 g=1 dTime=.35 dFb=.3 fxRet=.3 cThr=.5 cRatio=.45 cGain=.2 mDrive=.15 mVol=.72 "
      "v1=2 0 0 .25 .5 .25 .35 .7 .15 0 .7 v2=1 0 0 .4 .3 .4 .2 .8 0 .1 0 v3=0 1 0 .5 .3 .5 .5 1 .1 .1 .45 v4=1 0 2 .5 .25 .2 0 .1 0 0 .4 v5=1 0 0 .5 1 0 0 1 .15 .1 .85",
      { "X.........x.....", "................", "....x.......x...", "..x...x...x...x.", "xxxxxxxxxxxxxxxx" } },
    { "Lluvia metalica", "bpm=100 g=4 dTime=.48 dFb=.55 fxRet=.55 cThr=.6 cRatio=.3 mDrive=0 mVol=.72 lRate=.4 lDepth=.35 lVoice=2 lDest=0 lWave=6 "
      "v1=2 0 0 .22 .6 .15 .3 .6 .1 .15 .7 v2=2 1 1 .62 .3 .8 .15 .6 0 .45 .45 v3=2 2 0 .55 .5 .7 .45 .9 0 .45 .6 v4=1 2 2 .6 .55 .1 0 .2 0 .3 .45 v5=0 0 0 .5 .6 0 0 1 0 .3 .6",
      { "x.......x.......", "..q...p...q...p.", "x.xx.x.xx.x.x", "x...x...x...x...", "................" } },
    { "Rayo 140", "bpm=140 g=1 dTime=.22 dFb=.3 fxRet=.25 cThr=.45 cRatio=.55 cGain=.25 mDrive=.4 mVol=.66 "
      "v1=0 2 0 .28 .55 .35 .55 .8 .45 0 .88 v2=0 1 1 .45 .3 .5 .3 .55 .3 .2 .45 v3=1 2 2 .55 .3 .25 .45 .25 .3 .1 .6 v4=0 1 2 .6 .25 .5 .1 .45 .2 .05 .5 v5=0 0 0 .5 .6 0 0 1 0 .1 .6",
      { "X...X...X...X...", "..x...x..x....x.", "....x.......x...", "xxXxxxXxxxXxxxXx", "................" } },
    { "Inicio", "bpm=120 g=0 dTime=.4 dFb=.35 fxRet=.35 cThr=.6 cRatio=.3 mDrive=0 mVol=.72 "
      "v1=0 0 0 .3 .5 .1 .45 1 0 0 .8 v2=1 0 0 .4 .35 .4 .3 1 0 .1 .6 v3=0 1 0 .46 .35 .5 .5 1 0 .1 .7 v4=1 0 2 .5 .3 0 0 .1 0 0 .55 v5=0 0 0 .5 .6 0 0 1 0 .1 .7",
      { "................", "................", "................", "................", "................" } },
};
static constexpr int NUM_PRESETS = (int) (sizeof(PRESETS) / sizeof(PRESETS[0]));
