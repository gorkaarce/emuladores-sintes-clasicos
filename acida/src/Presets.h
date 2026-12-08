#pragma once
// Generado desde la versión web de ÁCIDA BL-1
namespace acida {
struct Preset { const char* name; float bpm; int wave; float cut, res, env, dec, acc; int dOn; float drive, tone, dlev, etime, efb, emix; const char* pat; };
static const Preset PRESETS[] = {
  { u8"Ácido clásico", 125.f, 0, 0.32f, 0.74f, 0.55f, 0.35f, 0.7f, 0, 0.5f, 0.5f, 0.55f, 0.4f, 0.35f, 0.15f, "c c:u . c:a d#:s f c . c:u:a a#:d . c g:d:s g#:d c:a ." },
  { u8"Squelch", 130.f, 0, 0.22f, 0.88f, 0.7f, 0.25f, 0.85f, 1, 0.35f, 0.5f, 0.55f, 0.4f, 0.35f, 0.12f, "c:as c:a c:u:a c:s d# c:a . f:u:s f:u c:a d#:s c:a c . a#:d:a c" },
  { u8"Hipnótico", 128.f, 0, 0.38f, 0.66f, 0.45f, 0.5f, 0.55f, 0, 0.5f, 0.5f, 0.55f, 0.4f, 0.35f, 0.25f, "c . c c:u . c . c:a . c c:u . c:s c:u ." },
  { u8"Rave 92", 138.f, 1, 0.3f, 0.8f, 0.62f, 0.3f, 0.8f, 1, 0.55f, 0.5f, 0.55f, 0.4f, 0.35f, 0.18f, "c:a c:u:s c d# g:a f:s d# c:u c:a a#:d:s c d#:u:a c c:u:s g:d c:a" },
  { u8"Dub ácido", 118.f, 0, 0.24f, 0.62f, 0.35f, 0.62f, 0.45f, 0, 0.5f, 0.5f, 0.55f, 0.4f, 0.6f, 0.45f, "c _ . . c:u:s c _ . g:d _ . . a#:d:s c _ ." },
  { u8"Acid techno", 140.f, 0, 0.28f, 0.82f, 0.66f, 0.28f, 0.8f, 1, 0.7f, 0.4f, 0.55f, 0.4f, 0.35f, 0.15f, "c:a c c:u c c:a:s d# c c:u c:a c f:s d# c:a c c:u:s c" },
  { u8"Electro ácido", 128.f, 1, 0.35f, 0.7f, 0.5f, 0.4f, 0.7f, 0, 0.5f, 0.5f, 0.55f, 0.6f, 0.35f, 0.3f, "c . . c:u . . a#:d . c:a . g:d . c:u:s d# . ." },
  { u8"IDM ácido", 112.f, 0, 0.3f, 0.85f, 0.6f, 0.45f, 0.75f, 1, 0.3f, 0.5f, 0.55f, 0.4f, 0.5f, 0.35f, "c:a d#:u:s f g#:d:a . c:u a#:s c:d:a . f:u:s d# . g:a" },
  { u8"Minimal ácido", 124.f, 0, 0.34f, 0.72f, 0.4f, 0.3f, 0.6f, 0, 0.5f, 0.5f, 0.55f, 0.4f, 0.35f, 0.22f, "c . . c:s c . . . c:a . . c:u:s c . . ." },
  { u8"Trance ácido", 138.f, 0, 0.36f, 0.76f, 0.58f, 0.32f, 0.65f, 0, 0.5f, 0.5f, 0.55f, 0.6f, 0.45f, 0.28f, "c c:u g d# c:u g:s a# c:u c c:u g d#:a c:u:s a#:d g c:u:a" },
  { u8"Lead · Sirena", 128.f, 0, 0.3f, 0.8f, 0.45f, 0.7f, 0.6f, 0, 0.5f, 0.5f, 0.55f, 0.6f, 0.45f, 0.3f, "c:u:s g _ _ _ . c:u:a _ a#:s g _ _ . . . ." },
  { u8"Lead · Himno", 132.f, 0, 0.32f, 0.72f, 0.4f, 0.75f, 0.55f, 0, 0.5f, 0.5f, 0.55f, 0.4f, 0.35f, 0.28f, "c _ _ d#:s f _ _ . g:s f _ d#:s c _ _ ." },
  { u8"Lead · Llamada", 126.f, 1, 0.34f, 0.75f, 0.5f, 0.6f, 0.7f, 1, 0.3f, 0.5f, 0.55f, 0.4f, 0.35f, 0.3f, "g:d:a _ . . c:u:s a# _ . g:d _ _ . c:a . . ." },
  { u8"Lead · Noche larga", 122.f, 0, 0.28f, 0.7f, 0.4f, 0.82f, 0.5f, 0, 0.5f, 0.5f, 0.55f, 0.6f, 0.55f, 0.4f, "c:s d# _ _ _ _ f:s g _ _ _ . d#:s c _ _" },
  { u8"Lead · Tres notas", 130.f, 0, 0.3f, 0.78f, 0.55f, 0.5f, 0.75f, 1, 0.25f, 0.5f, 0.55f, 0.4f, 0.35f, 0.22f, "c:a _ . c:u:s c _ . . g:d:a _ . . c:s c:u _ ." },
  { u8"Lead · Gancho", 134.f, 1, 0.36f, 0.74f, 0.48f, 0.6f, 0.65f, 0, 0.5f, 0.5f, 0.55f, 0.4f, 0.35f, 0.25f, "c _ c:u:s a# _ _ g:s f _ _ . . d#:s f _ ." },
  { u8"Acid · Bucle 303", 135.f, 0, 0.26f, 0.84f, 0.62f, 0.3f, 0.8f, 1, 0.45f, 0.5f, 0.55f, 0.4f, 0.35f, 0.15f, "c c c:u c d# c c:u:a c f:s d# c c:u c a#:d:s c c:a" },
  { u8"Acid · Ácido largo", 120.f, 0, 0.25f, 0.78f, 0.5f, 0.65f, 0.6f, 0, 0.5f, 0.5f, 0.55f, 0.4f, 0.5f, 0.35f, "c:s c:u:s _ g:s _ a#:d:s _ c . . c:a _ _ d#:u:s _ ." },
  { u8"Acid · Goa", 140.f, 1, 0.3f, 0.8f, 0.6f, 0.35f, 0.7f, 0, 0.5f, 0.5f, 0.55f, 0.4f, 0.5f, 0.3f, "c c:u c d c d#:u c d c c:u:a c d c f:u:s d# d" },
  { u8"Acid · Rebote", 128.f, 0, 0.3f, 0.8f, 0.55f, 0.35f, 0.75f, 0, 0.5f, 0.5f, 0.55f, 0.4f, 0.35f, 0.2f, "c . c:u:a . c . a#:d:s c . c:u . c:a g:d . c:u:s ." },
  { u8"Acid · Ritual", 118.f, 0, 0.24f, 0.76f, 0.5f, 0.55f, 0.6f, 1, 0.35f, 0.35f, 0.55f, 0.4f, 0.35f, 0.3f, "c _ c:a . c:s d# _ . c _ c:a . g:d:s f _ ." },
  { u8"Acid · Electro funk", 124.f, 1, 0.33f, 0.72f, 0.5f, 0.4f, 0.7f, 0, 0.5f, 0.5f, 0.55f, 0.6f, 0.35f, 0.25f, "c:a . . c . c:u:s a# . g:d . a#:d . c:a . d#:s c" },
  { u8"Acid · Detroit", 130.f, 0, 0.3f, 0.76f, 0.52f, 0.42f, 0.65f, 0, 0.5f, 0.5f, 0.55f, 0.4f, 0.35f, 0.22f, "c . d#:s f . g . f:s d# . c:u:a . a# g . f:s" },
};
static const int NUM_PRESETS = (int) (sizeof(PRESETS) / sizeof(PRESETS[0]));
}
