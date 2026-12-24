/* Sound and music, as windows.h beside it: waveOut, aux and MCI for the CD. */
#ifndef WA_MMSYSTEM_H
#define WA_MMSYSTEM_H
#include <windows.h>

#pragma pack(push, 1)       /* as in a .wav file */
typedef struct { WORD wFormatTag, nChannels; DWORD nSamplesPerSec, nAvgBytesPerSec; WORD nBlockAlign, wBitsPerSample, cbSize; } WAVEFORMATEX;
#pragma pack(pop)
typedef struct wavehdr { LPSTR lpData; DWORD dwBufferLength, dwBytesRecorded; DWORD_PTR dwUser; DWORD dwFlags, dwLoops; struct wavehdr *lpNext; DWORD_PTR reserved; } WAVEHDR;
typedef struct { WORD wMid, wPid; UINT vDriverVersion; char szPname[32]; DWORD dwFormats; WORD wChannels, wReserved1; DWORD dwSupport; } WAVEOUTCAPS;
typedef struct { WORD wMid, wPid; UINT vDriverVersion; char szPname[32]; WORD wTechnology, wReserved1; DWORD dwSupport; } AUXCAPS;
typedef struct { DWORD_PTR dwCallback; MCIDEVICEID wDeviceID; LPCSTR lpstrDeviceType, lpstrElementName, lpstrAlias; } MCI_OPEN_PARMS;
typedef struct { DWORD_PTR dwCallback; DWORD dwFrom, dwTo; } MCI_PLAY_PARMS;
typedef struct { DWORD_PTR dwCallback; DWORD dwTimeFormat, dwAudio; } MCI_SET_PARMS;
typedef struct { DWORD_PTR dwCallback, dwReturn; DWORD dwItem, dwTrack; } MCI_STATUS_PARMS;

#define WAVE_MAPPER 0xffffffffu
#define WAVE_FORMAT_PCM 1
#define WAVE_FORMAT_QUERY 1
#define CALLBACK_WINDOW 0x10000
#define WAVECAPS_VOLUME 4
#define WHDR_DONE 1
#define WHDR_PREPARED 2
#define WHDR_BEGINLOOP 4
#define WHDR_ENDLOOP 8
#define WHDR_INQUEUE 0x10
#define MM_WOM_DONE 0x3bd
#define AUXCAPS_CDAUDIO 1
#define AUXCAPS_AUXIN 2
#define AUXCAPS_VOLUME 1
#define MCI_OPEN 0x803
#define MCI_CLOSE 0x804
#define MCI_PLAY 0x806
#define MCI_STOP 0x808
#define MCI_PAUSE 0x809
#define MCI_SET 0x80d
#define MCI_STATUS 0x814
#define MCI_NOTIFY 1
#define MCI_FROM 4
#define MCI_TO 8
#define MCI_TRACK 0x10
#define MCI_STATUS_ITEM 0x100
#define MCI_SET_TIME_FORMAT 0x400
#define MCI_OPEN_TYPE 0x2000
#define MCI_STATUS_LENGTH 1
#define MCI_STATUS_POSITION 2
#define MCI_STATUS_NUMBER_OF_TRACKS 3
#define MCI_STATUS_MODE 4
#define MCI_STATUS_MEDIA_PRESENT 5
#define MCI_STATUS_TIME_FORMAT 6
#define MCI_STATUS_READY 7
#define MCI_STATUS_CURRENT_TRACK 8
#define MCI_MODE_STOP 525
#define MCI_MODE_PLAY 526
#define MCI_MODE_OPEN 530
#define MCI_FORMAT_MSF 2
#define MCI_FORMAT_TMSF 10
#define MCI_MSF_MINUTE(t) ((BYTE)(t))
#define MCI_MSF_SECOND(t) ((BYTE)((WORD)(t) >> 8))
#define MCI_MSF_FRAME(t) ((BYTE)((t) >> 16))
#define MCI_TMSF_TRACK(t) ((BYTE)(t))
#define MCI_TMSF_MINUTE(t) ((BYTE)((WORD)(t) >> 8))
#define MCI_TMSF_SECOND(t) ((BYTE)((t) >> 16))
#define MCI_TMSF_FRAME(t) ((BYTE)((t) >> 24))
#define MCI_MAKE_TMSF(t, m, s, f) ((DWORD)((BYTE)(t) | (WORD)(BYTE)(m) << 8 | ((DWORD)(BYTE)(s) | (WORD)(BYTE)(f) << 8) << 16))

#define WA_MM_API(F) \
    F(UINT, waveOutGetNumDevs, (void)) \
    F(MMRESULT, waveOutGetDevCaps, (UINT, WAVEOUTCAPS *, UINT)) \
    F(MMRESULT, waveOutOpen, (HWAVEOUT *, UINT, const WAVEFORMATEX *, DWORD_PTR, DWORD_PTR, DWORD)) \
    F(MMRESULT, waveOutClose, (HWAVEOUT)) \
    F(MMRESULT, waveOutPrepareHeader, (HWAVEOUT, WAVEHDR *, UINT)) \
    F(MMRESULT, waveOutUnprepareHeader, (HWAVEOUT, WAVEHDR *, UINT)) \
    F(MMRESULT, waveOutWrite, (HWAVEOUT, WAVEHDR *, UINT)) \
    F(MMRESULT, waveOutReset, (HWAVEOUT)) \
    F(MMRESULT, waveOutSetVolume, (HWAVEOUT, DWORD)) \
    F(MMRESULT, waveOutGetVolume, (HWAVEOUT, LPDWORD)) \
    F(UINT, auxGetNumDevs, (void)) \
    F(MMRESULT, auxGetDevCaps, (UINT, AUXCAPS *, UINT)) \
    F(MMRESULT, auxSetVolume, (UINT, DWORD)) \
    F(MMRESULT, auxGetVolume, (UINT, LPDWORD)) \
    F(MCIERROR, mciSendCommand, (MCIDEVICEID, UINT, DWORD, DWORD_PTR))
WA_MM_API(WA_API_DECLARE)
#define waveOutGetNumDevs w32_waveOutGetNumDevs
#define waveOutGetDevCaps w32_waveOutGetDevCaps
#define waveOutOpen w32_waveOutOpen
#define waveOutClose w32_waveOutClose
#define waveOutPrepareHeader w32_waveOutPrepareHeader
#define waveOutUnprepareHeader w32_waveOutUnprepareHeader
#define waveOutWrite w32_waveOutWrite
#define waveOutReset w32_waveOutReset
#define waveOutSetVolume w32_waveOutSetVolume
#define waveOutGetVolume w32_waveOutGetVolume
#define auxGetNumDevs w32_auxGetNumDevs
#define auxGetDevCaps w32_auxGetDevCaps
#define auxSetVolume w32_auxSetVolume
#define auxGetVolume w32_auxGetVolume
#define mciSendCommand w32_mciSendCommand

#define mmioFOURCC(a, b, c, d) ((DWORD)(a) | (DWORD)(b) << 8 | (DWORD)(c) << 16 | (DWORD)(d) << 24)
#endif
