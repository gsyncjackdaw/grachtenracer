#include "grachtenapp.h"

#include <algorithm>
#include "advanceddlg.h"
#include "engine/me3dapi.h"
#include "engine/meinput.h"
#include "engine/memixer.h"
#include "engine/meutil.h"
#include "engine/audio/meaudio.h"
#include "gameinfo.h"
#include "module.h"
#include "objectlist.h"
#include "sound.h"

// The 3D API in use; defined in engine/mecontrol.cpp. name guessed
extern ME3DAPI* g_unk0x522e6c;
// The MEMaterial default of 0x34; defined in engine/mematerial.cpp. name guessed
extern undefined4 g_unk0x522d4c;
// Read by FUN_00405890 just before it sets it to 1. The value is not placed
// yet, so its type and name are guesses.
extern undefined4 g_unk0x509fa4; // name guessed

// CGrachtenApp's member at 0xc4 the way 0x00406000 reads it: the key slot at
// 0x4c is a list of dwords. Same layout as CGameInfoBlock's slots. name guessed
struct CAppTrackBlock { // SIZE 0x5c, name guessed
    undefined m_unk0x00[0x4c];             // 0x00
    std::vector<unsigned long> m_values;   // 0x4c, name guessed
};

// FUNCTION: GRACHTEN 0x00404f30
CGrachtenApp::CGrachtenApp()
    : m_unk0xc0(0), m_unk0xd0(NULL), m_unk0xe4(), m_config(), m_unk0x154(true), m_unk0x15c(NULL),
      m_unk0x160(0), m_unk0x164(1.0f), m_unk0x16c(1.0f), m_unk0x170(false), m_unk0x174(NULL)
{
    // GlobalMemoryStatus wants a MEMORYSTATUS; the original keeps 0x20 bytes
    // on the stack and reads the fourth dword, so it cannot have used the
    // 0x40-byte struct. name guessed
    unsigned long aMem[8]; // name guessed
    GlobalMemoryStatus((LPMEMORYSTATUS) aMem);
    m_unk0x158 = aMem[3]; // name guessed
}

DECOMP_SIZE_ASSERT(CAppEntry, 0x20)
DECOMP_SIZE_ASSERT(CHighScoreEntry, 0x08)
DECOMP_SIZE_ASSERT(CAppRecord, 0x14)
DECOMP_SIZE_ASSERT(CAppFile, 0xac)

// The original owner of this one-line function is unknown. It frees its
// argument through operator delete. The `ret 4` (the callee pops the
// argument) means the original used the __stdcall convention: it is
// called that way from library-side glue at 0x004e8aae.
// name guessed
// FUNCTION: GRACHTEN 0x00405740
void __stdcall DeleteUnknownPtr(void* p_ptr) // name guessed
{
    delete p_ptr;
}

// Closes the game down. It drops the world and the audio manager, switches
// the input devices off, writes the settings, the high scores and the
// profiles, sets the mixer back to the stored volume and mute flag, and
// deletes the main window. Returns 0. name guessed
// FUNCTION: GRACHTEN 0x00405750
int CGrachtenApp::ExitInstance()
{
    FUN_004060b0(0);
    g_objectList.Reset();
    DeleteGameInfo();

    if (m_unk0x15c != NULL) {
        delete m_unk0x15c;
    }
    m_unk0x15c = NULL;

    MEShutdown3D();
    MEDeleteAudioManager();
    if (g_mouse) {
        g_mouse->VTable0x0c(false);
    }
    if (g_joystick) {
        g_joystick->VTable0x0c(false);
    }
    if (g_keyboard) {
        g_keyboard->VTable0x0c(false);
    }

    m_config.FUN_00462020("\\GrachtenRacer.cfg");
    CAppRecord* pRec = &m_unk0xe4; // name guessed
    if (m_unk0xe4.m_items.begin() != NULL && pRec->m_items.end() - m_unk0xe4.m_items.begin() != 0) {
        pRec->FUN_0040bc30();
        FUN_00408ad0("\\highscore.iff", 0, pRec);
    }
    std::vector<CAppEntry>* pProfiles = &m_entries; // name guessed
    if (pProfiles->begin() != NULL && pProfiles->end() - pProfiles->begin() != 0) {
        FUN_00409fa0("\\profile.iff", 0, pProfiles);
    }

    MESetVolume(2, m_unk0x16c);
    MESetMuted(2, m_unk0x170);
    MEShutdown();

    if (m_pMainWnd != NULL) {
        delete m_pMainWnd;
    }
    m_pMainWnd = NULL;
    if (m_unk0x174 != NULL) {
        CloseHandle(m_unk0x174);
        m_unk0x174 = NULL;
    }

    FUN_0041b560();
    return 0;
}

// Brings the game up: switches the three input devices on, hands the main
// window to the settings, reads the audio settings and starts the audio
// manager with the menu music, and copies what CGameInfo loaded into the app.
// Returns false when the 3D API or the audio manager is not ready.
// name guessed
// FUNCTION: GRACHTEN 0x00405890
bool CGrachtenApp::FUN_00405890() // name guessed
{
    if (g_mouse != NULL) {
        g_mouse->VTable0x0c(true);
    }
    if (g_joystick != NULL) {
        g_joystick->VTable0x0c(true);
    }
    if (g_keyboard != NULL) {
        g_keyboard->VTable0x0c(true);
    }

    m_config.FUN_0047cb00((int) m_pMainWnd->m_hWnd);
    if (!g_unk0x522e6c->m_unk0x04) {
        return false;
    }

    switch (m_config.GetUnk0x54()) {
    case 0:
        g_unk0x522d4c = 2;
        break;
    case 1:
        g_unk0x522d4c = 1;
        break;
    case 2:
        g_unk0x522d4c = 0;
        break;
    }

    m_config.m_audio.CreateManager(m_pMainWnd->m_hWnd, "Media\\audioinfo.iff");
    if (!g_audioManager->m_ready) {
        return false;
    }
    m_unk0x15c = (CAppObject*) g_audioManager->GetStereoSource(
        "Media\\Menu\\MenuMusicLoop.wav", NULL, true);
    MESetVolume(2, m_config.m_audio.m_unk0x08);
    MESetMuted(2, false);

    CGameInfo* pInfo = GetGameInfo(); // name guessed
    if (pInfo == NULL) {
        return false;
    }
    m_unk0xc4 = (CTrackList*) pInfo->GetFirstBlock();
    m_unk0xc8[0] = pInfo->GetUnk();
    m_unk0xc8[1] = (unsigned long) pInfo->GetFirstString();
    m_unk0xc0 = 0;

    FUN_004060b0(g_unk0x509fa4);
    g_unk0x509fa4 = 1;
    return true;
}

// Opens the "advanced" options dialog with the main window minimized, and
// afterwards writes the settings, the high scores and the profiles and puts
// the main window back the way the command line asked for. Returns whether
// the dialog ended with OK. name guessed
// FUNCTION: GRACHTEN 0x004059e0
bool CGrachtenApp::FUN_004059e0() // name guessed
{
    m_pMainWnd->ShowWindow(SW_SHOWMINIMIZED);

    CAdvancedDlg aDlg(m_pMainWnd); // name guessed
    bool bOk = (aDlg.DoModal() == IDOK); // name guessed

    m_config.UpdateAPI();
    m_config.FUN_00462020("\\GrachtenRacer.cfg");

    CAppRecord* pRec = &m_unk0xe4; // name guessed
    if (m_unk0xe4.m_items.begin() != NULL && pRec->m_items.end() - m_unk0xe4.m_items.begin() != 0) {
        m_unk0xe4.FUN_0040bc30();
        CAppFile aFile("\\highscore.iff", 0, 1); // name guessed
        if (aFile.m_unk0x7c == 0) {
            FUN_0040c3e0(&aFile, pRec);
        }
    }

    std::vector<CAppEntry>* pProfiles = &m_entries; // name guessed
#pragma inline_depth(0)
    if (pProfiles->size() != 0) {
        FUN_00409fa0("\\profile.iff", 0, pProfiles);
    }
#pragma inline_depth()

    m_pMainWnd->ShowWindow(m_nCmdShow);
    m_pMainWnd->UpdateWindow();
    return bOk;
}

// CMainWindow's OnMenuSelect calls this with false when the menu closed and
// true when it opened. The current module hears about it first; without one,
// the flag is only stored. name guessed
// FUNCTION: GRACHTEN 0x00405c20
void CGrachtenApp::FUN_00405c20(bool p_flag) // name guessed
{
    if (m_unk0xd0 != NULL) {
        m_unk0xd0->VTable0x04(p_flag);
        m_unk0x154 = p_flag;
    }
    else {
        m_unk0x154 = p_flag;
    }
}

// CMainWindow's OnClose calls this: it asks the current module whether the
// window may close, and runs FUN_004060b0 when the module says yes.
// Returns true when there is no module. name guessed
// FUNCTION: GRACHTEN 0x00405c60
bool CGrachtenApp::FUN_00405c60() // name guessed
{
    bool bClose = true; // name guessed
    if (m_unk0xd0 != NULL) {
        bClose = m_unk0xd0->VTable0x08();
        if (bClose) {
            FUN_004060b0(0);
        }
    }
    return bClose;
}

// Asks GlobalMemoryStatus again and returns the difference with the number
// the constructor stored at m_unk0x158: how much memory has been used since
// the game started. The debug string at 0x0050dc5c prints it.
// name guessed
// FUNCTION: GRACHTEN 0x00405c90
unsigned long CGrachtenApp::FUN_00405c90() // name guessed
{
    unsigned long aMem[8]; // name guessed
    GlobalMemoryStatus((LPMEMORYSTATUS) aMem);
    return m_unk0x158 - aMem[3];
}

// The single instance of the application object; its constructor and
// destructor run through the CRT start-up table. name guessed
// GLOBAL: GRACHTEN 0x0051feb0
CGrachtenApp theApp;

// The profile the game is playing: CGameConfig::m_unk0x3c holds the index of
// the entry in m_entries, -1 when there is none. Out of range gives NULL.
// name guessed
// FUNCTION: GRACHTEN 0x00405cc0
CAppEntry* CGrachtenApp::FUN_00405cc0() // name guessed
{
    if (m_config.m_unk0x3c >= 0 && m_config.m_unk0x3c < m_entries.size()) {
        return &m_entries[m_config.m_unk0x3c];
    }
    return NULL;
}

// The profile menus use this to make the named profile the current one. The
// name is cut to 15 characters and compared with the second CString of every
// entry (case insensitive). A match stores its index in the settings;
// without one a fresh CAppEntry is appended to m_entries first. name guessed
// FUNCTION: GRACHTEN 0x00405d00
void CGrachtenApp::FUN_00405d00(const char* p_name)
{
    CString name = CString(p_name).Left(15); // name guessed
    for (int i = 0; i < m_entries.size(); i++) {
        if (m_entries[i].m_unk0x04.CompareNoCase(name) == 0) { // name guessed
            m_config.m_unk0x3c = i;
            return;
        }
    }

    {
        CAppEntry entry(name); // name guessed
#pragma inline_depth(0)
        m_entries.insert(m_entries.end(), 1, entry);
#pragma inline_depth()
    }
    m_config.m_unk0x3c = m_entries.size() - 1;
}

// The first CString of the current profile names a CGameInfoBlock; the
// function looks up that block's index in the list at CGameInfo+0x04 and
// the index of p_value in the same list, and says false only when p_value
// comes after the block there. What it is used for is not known yet.
// name guessed
// FUNCTION: GRACHTEN 0x00405ee0
bool CGrachtenApp::FUN_00405ee0(unsigned long p_value) // name guessed
{
    CAppEntry* pEntry; // name guessed
    if (m_config.m_unk0x3c >= 0 && m_config.m_unk0x3c < m_entries.size()) {
        pEntry = &m_entries[m_config.m_unk0x3c];
    }
    else {
        pEntry = NULL;
    }

    CGameInfo* pGameInfo = GetGameInfo();
    if (pEntry == NULL || pGameInfo == NULL) {
        return false;
    }

    int nIndex = pGameInfo->FindIndexByName(pEntry->m_unk0x00); // name guessed
    int nFound = pGameInfo->FindValue(p_value); // name guessed
    return nFound == 0 || nFound <= nIndex + 1;
}

// Same lookup of the current profile's CGameInfoBlock: when it is in the
// list its own list of dwords (0x004028e0) is searched for p_value, and
// otherwise the list at CGameInfo+0xfc is. name guessed
// FUNCTION: GRACHTEN 0x00405f60
bool CGrachtenApp::FUN_00405f60(unsigned long p_value) // name guessed
{
    CAppEntry* pEntry; // name guessed
    if (m_config.m_unk0x3c >= 0 && m_config.m_unk0x3c < m_entries.size()) {
        pEntry = &m_entries[m_config.m_unk0x3c];
    }
    else {
        pEntry = NULL;
    }

    CGameInfo* pGameInfo = GetGameInfo();
    if (pEntry == NULL || pGameInfo == NULL) {
        return false;
    }

    std::vector<CGameInfoBlock*>& rBlocks =
        *(std::vector<CGameInfoBlock*>*) &pGameInfo->m_unk0x00; // name guessed
    int nIndex = pGameInfo->FindIndexByName(pEntry->m_unk0x00); // name guessed
    if (nIndex >= 0 && rBlocks.begin() != NULL
            && nIndex < rBlocks.size()) {
        return rBlocks[nIndex]->HasValue(p_value);
    }

    return pGameInfo->HasValue(p_value);
}

// Refills the global object list: the old entries are dropped, the app's
// dword at 0xcc goes in first with 1, and the dwords of the current track
// block's key slot at 0x4c follow with 2. Filling stops when the list holds
// six entries, and an entry is skipped when it is the object the list's first
// entry points at. What the numbers mean is not known yet. name guessed
// FUNCTION: GRACHTEN 0x00406000
void CGrachtenApp::FUN_00406000(bool p_flag) // name guessed
{
    g_objectList.DropEntries();
    if (m_unk0xc8[1] != 0) {
        g_objectList.AddEntry(1, m_unk0xc8[1]);
    }

    if (p_flag) {
        CObjectEntry* pFirst = g_objectList.m_block.m_first; // name guessed
        for (unsigned long i = 0;
                i < ((CAppTrackBlock*) m_unk0xc4)->m_values.size(); i++) {
            if (pFirst != NULL
                    && (unsigned long) (g_objectList.m_block.m_last - pFirst) >= 6) {
                break;
            }
            if (m_unk0xc8[1] == 0
                    || ((CAppTrackBlock*) m_unk0xc4)->m_values[i] != pFirst->m_unk0x04) {
                g_objectList.AddEntry(2, ((CAppTrackBlock*) m_unk0xc4)->m_values[i]);
                pFirst = g_objectList.m_block.m_first;
            }
        }
    }
}

// STUB: GRACHTEN 0x004060b0
void CGrachtenApp::FUN_004060b0(int p_unk)
{
    // TODO
}

// FUNCTION: GRACHTEN 0x00408260
bool CGrachtenApp::HasJoystick() // name guessed
{
    return g_joystick && g_joystick->m_unk0x04;
}

// Makes sure a player profile is selected: when the settings' index already
// points at an entry it does nothing, otherwise it reads the registered name
// ("FullName" under HKLM\Software\Davilex\Shared\Registration) and hands it
// to FUN_00405d00, which makes it the current profile. When the registry
// cannot give a name it logs why and selects the string-table text 10148
// instead. name guessed
// FUNCTION: GRACHTEN 0x00408300
void CGrachtenApp::FUN_00408300() // name guessed
{
    HKEY key;             // name guessed
    DWORD size = 0x100;   // name guessed
    DWORD type = 0;       // name guessed
    char name[256];       // name guessed

    if (m_config.m_unk0x3c >= 0 && m_config.m_unk0x3c < m_entries.size()
            && m_entries.begin() + m_config.m_unk0x3c != NULL) {
        return;
    }

    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "Software\\Davilex\\Shared\\Registration",
                0, KEY_READ, &key) != 0) {
        MEDebugPrint("Unable to open HKEY_LOCAL_MACHINE\\Software\\Davilex\\"
                "Shared\\Registration\n");
    }
    else {
        if (RegQueryValueExA(key, "FullName", NULL, &type, (LPBYTE) name, &size) == 0
                && type == REG_SZ) {
            RegCloseKey(key);
            FUN_00405d00(name);
            return;
        }
        RegCloseKey(key);
        MEDebugPrint("Unable to read FullName from the registry\n");
    }

    FUN_00405d00(g_stringTable.GetString(10148));
}

// STUB: GRACHTEN 0x00408ad0
void FUN_00408ad0(const char* p_path, int p_unk, CAppRecord* p_list)
{
    // TODO
}

// STUB: GRACHTEN 0x00409fa0
void FUN_00409fa0(const char* p_path, int p_unk, std::vector<CAppEntry>* p_list)
{
    // TODO
}

// The original exe has no decompiled function using these std::vector
// instantiations yet: the CGrachtenApp methods that call them (calls at
// 0x004055b8, 0x00405668 and 0x00405db2) are still to do. Taking the
// members' address here instantiates the shared copies the original obj
// kept and keeps the linker from dropping them. Delete these holders once
// those methods are decompiled.
static CAppEntry* (std::vector<CAppEntry>::*const g_insertOne)(CAppEntry*, const CAppEntry&) =
    &std::vector<CAppEntry>::insert;
static void (std::vector<CAppEntry>::*const g_insertMany)(CAppEntry*, unsigned int, const CAppEntry&) =
    &std::vector<CAppEntry>::insert;

// VC6 cannot take the address of a destructor, so the two ~vector copies
// are kept by static objects: their CRT start-up stubs register the
// destructors, as they did for the global objects in the original exe
// (the atexit thunks at 0x004e2331 and 0x004e2381 jump to ~vector).
// name guessed
static std::vector<CString> g_wordList; // name guessed
// name guessed
static std::vector<CAppEntry> g_entryList; // name guessed

// The static above did not keep ~vector<CString>; this explicit call does.
// Depth 0 keeps the call out of line. Delete this when the CGrachtenApp
// method that uses the word list is decompiled.
// not in the exe, name guessed
#pragma inline_depth(0)
void CGrachtenApp::DropWordList()
{
    g_wordList.~vector();
}
#pragma inline_depth()

// STUB: GRACHTEN 0x0040a770
CAppFile::~CAppFile()
{
    // TODO
}

// STUB: GRACHTEN 0x0040b960
CAppRecord::CAppRecord()
    : m_unk0x10(0)
{
    // TODO
}

// STUB: GRACHTEN 0x0040b980
CAppRecord::~CAppRecord()
{
    // TODO
}

// STUB: GRACHTEN 0x0040bc30
void CAppRecord::FUN_0040bc30()
{
    // TODO
}

// A blank entry: both strings empty, 1 at +8, +0x0d and +0x0e set, +0x0c
// cleared and an empty string list. The order of the four numbers follows
// the order the original's initializer list wrote them in. name guessed
// FUNCTION: GRACHTEN 0x0040d540
CAppEntry::CAppEntry() : m_unk0x08(1), m_unk0x0d(1), m_unk0x0e(1), m_unk0x0c(0)
{
}

// What a fresh profile entry holds: an empty first string, the name in the
// second, 1 at +8 and the bytes +0xd and +0xe, and an empty string list.
// The name is cut to 15 characters by the caller. name guessed
// STUB: GRACHTEN 0x0040d580
CAppEntry::CAppEntry(const char* p_name) // name guessed
{
    // TODO
}

// True when p_name is in the entry's list, or when the current profile has
// its byte at 0x0e clear. names guessed
// FUNCTION: GRACHTEN 0x0040d5f0
bool CAppEntry::FUN_0040d5f0(const CString& p_name)
{
    if (!theApp.FUN_00405cc0()->m_unk0x0e) {
        return true;
    }
    return std::find(m_list.begin(), m_list.end(), p_name) != m_list.end();
}

// STUB: GRACHTEN 0x0041b560
void FUN_0041b560()
{
    // TODO
}

// STUB: GRACHTEN 0x00465440
CAppFile::CAppFile(const char* p_path, int p_unk, int p_flag)
{
    // TODO
}
