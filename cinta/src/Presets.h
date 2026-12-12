#pragma once
// Presets de pedalera y canales (los sonidos cargados se mantienen). Valores en unidades reales; lo no indicado vuelve a su valor por defecto.
struct CintaPreset { const char* name; const char* values; };
static const CintaPreset PRESETS[] = {
    { "Inicial", "" },
    { "Basinski: desintegración", "dis=0.55 age=0.35 wow=0.35 flut=0.1 sat=0.35 hiss=0.15 eOn=0 rSize=0.8 rMix=0.4" },
    { "Eno: bucles desfasados", "ln1=0.23 ln2=0.31 ln3=0.37 ln4=0.43 pan1=0.2 pan2=0.8 pan3=0.4 pan4=0.6 eOn=0 rSize=0.9 rMix=0.45 wow=0.15" },
    { "Space Echo dub", "eModel=0 eHeads=4 eRate=0.55 eInt=0.7 eVol=0.6 eBass=0.4 eTreb=0.4 eWow=0.35 mOn=1 mMix=0.3 rOn=0" },
    { "Space Echo autooscilante", "eModel=0 eHeads=6 eRate=0.35 eInt=0.98 eVol=0.5 eWow=0.5" },
    { "Echoplex cálido", "eModel=1 eRate=0.45 eInt=0.55 eVol=0.55 eTreb=0.35 sat=0.45 rMix=0.2" },
    { "Echorec psicodélico", "eModel=2 eHeads=7 eRate=0.5 eInt=0.6 eVol=0.6 eWow=0.4 cOn=1 cMix=0.4 rMix=0.3" },
    { "Frippertronics", "eModel=3 eRate=0.4 eInt=0.85 eVol=0.7 eTreb=0.7 eWow=0.15 rMix=0.2 tModel=0" },
    { "Nube helada", "nOn=1 nSize=0.55 nDens=0.6 nSpread=0.6 nPitch=0.3 nMix=0.8 nFrz=0 rSize=0.9 rMix=0.5 eOn=0" },
    { "Casete roto", "tModel=1 wow=0.7 flut=0.6 sat=0.6 hiss=0.4 age=0.6 eOn=0 rOn=0" },
    { "Microcasete fantasma", "tModel=2 wow=0.5 flut=0.5 sat=0.5 hiss=0.3 age=0.4 eModel=1 eInt=0.5 rMix=0.35" },
    { "Muelle surf", "mOn=1 mDec=0.7 mTone=0.65 mMix=0.55 eHeads=0 eRate=0.7 eInt=0.25 eVol=0.35 rOn=0" },
    { "Octavas fantasma", "spd2=-12 spd3=12 spd4=-24 cOn=1 nOn=1 nPitch=0.6 nMix=0.5 rMix=0.4" },
    { "Bucles que respiran", "lfoSt1=0.3 lfoEn1=-0.3 lfoRate1=0.25 lfoSt2=0.2 lfoEn2=-0.2 lfoRate2=0.2 lfoShape2=5 lfoSt3=0.4 lfoEn3=0.4 lfoRate3=0.15 lfoShape3=1 ln1=0.3 ln2=0.3 ln3=0.2 rMix=0.35" },
    { "Granos a la deriva", "gr1=1 gr2=1 gr3=1 gr4=1 scan1=0.1 scan2=-0.15 scan3=0.25 scan4=0 gSize1=0.55 gSize2=0.6 gDens1=0.55 gDens2=0.5 gSpray1=0.3 gSpray2=0.4 lfoSt1=0.3 lfoShape1=5 lfoRate1=0.2 spd2=-12 nOn=0 rSize=0.9 rMix=0.45 eOn=0" },
    { "Granos rotos + eco", "gr3=1 gr4=1 gSize3=0.15 gDens3=0.7 gSpray3=0.8 gSize4=0.1 gDens4=0.6 scan3=1 scan4=-1 lfoSt3=0.6 lfoEn3=0.6 lfoShape3=4 lfoRate3=0.55 eModel=0 eHeads=6 eInt=0.6 eVol=0.5" },
    { "Limpio", "tOn=0 eOn=0 rOn=0" },
};
static constexpr int NUM_PRESETS = (int) (sizeof(PRESETS) / sizeof(PRESETS[0]));
