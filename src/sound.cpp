#include <cstdio>

#include <miniaudio.h>

#include "files.h"
#include "sound.h"

#define MASTER_VOLUME 0.75f // folga para vários sons ao mesmo tempo não distorcerem
#define MUSIC_VOLUME 0.45f
#define NUM_VOICES 4 // quantas vezes o mesmo efeito pode soar ao mesmo tempo

// =========================
// Arquivos
// =========================

static ma_engine g_engine;
static ma_sound g_music;
static bool g_open = false;
static bool g_has_music = false;

struct Effect
{
    const char* filename;
    float volume;
    ma_sound voices[NUM_VOICES];
    int num_voices; // zero se o arquivo não pôde ser lido
    int next_voice;
};

static Effect g_laser       = { "data/sons/laser.wav",       0.5f, {}, 0, 0 };
static Effect g_empty       = { "data/sons/sem_municao.wav", 0.6f, {}, 0, 0 };
static Effect g_explosion   = { "data/sons/explosao.wav",    0.7f, {}, 0, 0 };
static Effect g_impact      = { "data/sons/impacto.wav",     0.9f, {}, 0, 0 };
static Effect g_cow         = { "data/sons/vaca.wav",        0.8f, {}, 0, 0 };
static Effect g_phase       = { "data/sons/fase.wav",        0.8f, {}, 0, 0 };
static Effect g_defeat      = { "data/sons/fim.wav",         1.0f, {}, 0, 0 };
static Effect g_victory     = { "data/sons/vitoria.wav",     0.9f, {}, 0, 0 };
static Effect* const g_effects[] = { &g_laser, &g_empty, &g_explosion, &g_impact, &g_cow, &g_phase, &g_defeat, &g_victory };

static bool LoadSound(const char* filename, float volume, ma_sound* sound)
{
    // Lê o arquivo inteiro agora, para não travar um quadro na hora de tocar
    const ma_uint32 flags = MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_SPATIALIZATION;
    if (ma_sound_init_from_file(&g_engine, ProjectFile(filename).c_str(), flags, NULL, NULL, sound) != MA_SUCCESS)
    {
        fprintf(stderr, "WARNING: Cannot load sound \"%s\".\n", filename);
        return false;
    }
    ma_sound_set_volume(sound, volume);
    return true;
}

static void LoadEffect(Effect* effect)
{
    while (effect->num_voices < NUM_VOICES && LoadSound(effect->filename, effect->volume, &effect->voices[effect->num_voices]))
    {
        effect->num_voices++;
    }
}

void OpenSound()
{
    if (ma_engine_init(NULL, &g_engine) != MA_SUCCESS)
    {
        fprintf(stderr, "WARNING: No sound device. The game will be silent.\n");
        return;
    }
    g_open = true;
    SetMuted(false);

    for (Effect* effect : g_effects)
    {
        LoadEffect(effect);
    }

    g_has_music = LoadSound("data/sons/musica.flac", MUSIC_VOLUME, &g_music);
    if (g_has_music)
    {
        ma_sound_set_looping(&g_music, MA_TRUE);
        ma_sound_start(&g_music);
    }
}

void CloseSound()
{
    if (!g_open)
    {
        return;
    }

    for (Effect* effect : g_effects)
    {
        for (int i = 0; i < effect->num_voices; ++i)
        {
            ma_sound_uninit(&effect->voices[i]);
        }
        effect->num_voices = 0;
    }
    if (g_has_music)
    {
        ma_sound_uninit(&g_music);
    }
    ma_engine_uninit(&g_engine);
    g_open = false;
}

// =========================
// Reprodução
// =========================

static void Play(Effect* effect)
{
    if (effect->num_voices == 0)
    {
        return;
    }

    // Um tiro atrás do outro não corta o som do anterior
    ma_sound* voice = &effect->voices[effect->next_voice];
    effect->next_voice = (effect->next_voice + 1) % effect->num_voices;
    ma_sound_seek_to_pcm_frame(voice, 0);
    ma_sound_start(voice);
}

void PlayGameSounds(const Game& game)
{
    const GameEvents& events = game.events;
    if (events.shot)
    {
        Play(&g_laser);
    }
    if (events.emptyShot)
    {
        Play(&g_empty);
    }
    if (events.asteroidDestroyed || events.cowDestroyed)
    {
        Play(&g_explosion);
    }
    if (events.earthHit && !events.ended)
    {
        Play(&g_impact);
    }
    if (events.cowAppeared || events.cowDestroyed)
    {
        Play(&g_cow);
    }
    if (events.phaseStarted)
    {
        Play(&g_phase);
    }
    if (events.ended)
    {
        Play(game.player.gameOver == GameOver::Victory ? &g_victory : &g_defeat);
    }
}

void SetMuted(bool muted)
{
    if (g_open)
    {
        ma_engine_set_volume(&g_engine, muted ? 0.0f : MASTER_VOLUME);
    }
}
