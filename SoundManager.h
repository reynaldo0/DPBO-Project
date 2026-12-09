#ifndef SOUND_MANAGER_H
#define SOUND_MANAGER_H

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <fstream>
#include <vector>
#include <string>
#include <cstring>

// Memutar musik latar (MCI: mendukung .mp3 / .wav) bersamaan dengan efek suara (.wav)
class SoundManager
{
private:
    typedef BOOL (WINAPI *PlaySoundAFunc)(LPCSTR, HMODULE, DWORD);
    typedef DWORD (WINAPI *MciSendStringAFunc)(LPCSTR, LPSTR, UINT, HWND);

    static const DWORD FLAG_ASYNC = 0x0001;
    static const DWORD FLAG_NODEFAULT = 0x0002;
    static const DWORD FLAG_MEMORY = 0x0004;

    HMODULE winmmLib;
    PlaySoundAFunc playSoundFn;
    MciSendStringAFunc mciSendFn;

    std::vector<unsigned char> cueWav;
    std::vector<unsigned char> ballWav;
    std::vector<unsigned char> railWav;
    std::vector<unsigned char> pocketWav;
    std::vector<unsigned char> foulWav;
    std::vector<unsigned char> clickWav;
    std::vector<unsigned char> winWav;

    DWORD lastBallHitMs;
    DWORD lastRailHitMs;
    DWORD priorityUntilMs;

    bool sfxMuted;
    bool musicMuted;
    bool bgmOpened;

    bool fileExists(const std::string& path) const
    {
        std::ifstream f(path.c_str(), std::ios::binary);
        return f.good();
    }

    void loadWavFile(const std::string& path, std::vector<unsigned char>& buffer)
    {
        std::ifstream file(path.c_str(), std::ios::binary | std::ios::ate);
        if (!file.is_open()) return;

        std::streamsize size = file.tellg();
        if (size <= 0) return;

        file.seekg(0, std::ios::beg);
        buffer.resize(static_cast<size_t>(size));
        file.read(reinterpret_cast<char*>(&buffer[0]), size);
    }

    void startBackgroundMusic()
    {
        if (mciSendFn == NULL) return;

        // Prioritaskan bgm.mp3 jika pengguna menambahkan lagu sendiri, fallback ke bgm.wav
        std::string bgmPath;
        if (fileExists("sounds/bgm.mp3"))
        {
            bgmPath = "sounds/bgm.mp3";
        }
        else if (fileExists("sounds/bgm.wav"))
        {
            bgmPath = "sounds/bgm.wav";
        }
        else
        {
            return;
        }

        std::string openCmd = "open \"" + bgmPath + "\" type mpegvideo alias billiard_bgm";
        if (mciSendFn(openCmd.c_str(), NULL, 0, NULL) == 0)
        {
            bgmOpened = true;
            mciSendFn("setaudio billiard_bgm volume to 360", NULL, 0, NULL);
            mciSendFn("play billiard_bgm repeat", NULL, 0, NULL);
        }
    }

    void playWav(const std::vector<unsigned char>& wav, DWORD lockMs = 0)
    {
        if (sfxMuted || !playSoundFn || wav.empty()) return;

        DWORD now = GetTickCount();
        if (lockMs == 0 && now < priorityUntilMs)
        {
            return;
        }

        if (lockMs > 0)
        {
            priorityUntilMs = now + lockMs;
        }

        playSoundFn(
            reinterpret_cast<const char*>(&wav[0]),
            NULL,
            FLAG_MEMORY | FLAG_ASYNC | FLAG_NODEFAULT
        );
    }

public:
    SoundManager()
    {
        winmmLib = LoadLibraryA("winmm.dll");
        playSoundFn = NULL;
        mciSendFn = NULL;

        if (winmmLib != NULL)
        {
            FARPROC pPlay = GetProcAddress(winmmLib, "PlaySoundA");
            std::memcpy(&playSoundFn, &pPlay, sizeof(playSoundFn));

            FARPROC pMci = GetProcAddress(winmmLib, "mciSendStringA");
            std::memcpy(&mciSendFn, &pMci, sizeof(mciSendFn));
        }

        lastBallHitMs = 0;
        lastRailHitMs = 0;
        priorityUntilMs = 0;
        sfxMuted = false;
        musicMuted = false;
        bgmOpened = false;

        // Muat efek suara dari folder sounds/
        loadWavFile("sounds/cue.wav", cueWav);
        loadWavFile("sounds/ball.wav", ballWav);
        loadWavFile("sounds/rail.wav", railWav);
        loadWavFile("sounds/pocket.wav", pocketWav);
        loadWavFile("sounds/foul.wav", foulWav);
        loadWavFile("sounds/click.wav", clickWav);
        loadWavFile("sounds/win.wav", winWav);

        // Jalankan musik latar secara berulang (loop)
        startBackgroundMusic();
    }

    ~SoundManager()
    {
        if (playSoundFn != NULL)
        {
            playSoundFn(NULL, NULL, 0);
        }
        if (bgmOpened && mciSendFn != NULL)
        {
            mciSendFn("stop billiard_bgm", NULL, 0, NULL);
            mciSendFn("close billiard_bgm", NULL, 0, NULL);
        }
        if (winmmLib != NULL)
        {
            FreeLibrary(winmmLib);
        }
    }

    void toggleMute()
    {
        sfxMuted = !sfxMuted;
        if (sfxMuted && playSoundFn != NULL)
        {
            playSoundFn(NULL, NULL, 0);
        }
    }

    void toggleMusic()
    {
        musicMuted = !musicMuted;
        if (!bgmOpened || mciSendFn == NULL) return;

        if (musicMuted)
        {
            mciSendFn("pause billiard_bgm", NULL, 0, NULL);
        }
        else
        {
            mciSendFn("resume billiard_bgm", NULL, 0, NULL);
        }
    }

    bool isMuted() const
    {
        return sfxMuted;
    }

    bool isMusicMuted() const
    {
        return musicMuted;
    }

    void playCueHit(float powerRatio)
    {
        (void)powerRatio;
        playWav(cueWav, 50);
    }

    void playBallHit(float impactSpeed)
    {
        if (impactSpeed < 22.f) return;
        DWORD now = GetTickCount();
        if (now - lastBallHitMs < 35) return;
        lastBallHitMs = now;
        playWav(ballWav, 0);
    }

    void playRailHit(float impactSpeed)
    {
        if (impactSpeed < 28.f) return;
        DWORD now = GetTickCount();
        if (now - lastRailHitMs < 45) return;
        lastRailHitMs = now;
        playWav(railWav, 0);
    }

    void playPocket()
    {
        playWav(pocketWav, 180);
    }

    void playFoul()
    {
        playWav(foulWav, 240);
    }

    void playClick()
    {
        playWav(clickWav, 0);
    }

    void playWin()
    {
        playWav(winWav, 550);
    }
};

#endif
