// G64LinkStubs.cpp - non-Windows definitions for symbols whose real
// implementation lives in Win32-only code (WinMain crash handler, registry,
// FTP patcher, Miles WWAudio, WinHTTP REST client, CreateProcess workers).
//
// Each stub keeps the engine's "feature unavailable" path: lookups fail,
// downloads report an error, worker processes cannot start.
#ifndef _WIN32

#include "PreRTS.h"

#include <string>

#include "Common/WorkerProcess.h"
#include "GameNetwork/RestClient.h"
#include "WWDownload/Download.h"
#include "WWDownload/Registry.h"
#include "WWDownload/ftp.h"
#include "WWAudio/AudibleSound.h"
#include "WWAudio/SoundChunkIDs.h"
#include "persistfactory.h"
#include "definitionclassids.h"

// ---------------------------------------------------------------------------
// WinMain.cpp crash-diagnostic globals (stamped by GameLogic's update loop).
// ---------------------------------------------------------------------------
class Win32Mouse;
Win32Mouse* TheWin32Mouse = nullptr;

extern "C" {
    char g_lastUpdateModuleName[128] = "";
    unsigned g_lastUpdateObjectId = 0;
    char g_lastUpdateObjectTemplate[128] = "";
    unsigned g_lastUpdateFrame = 0;
    const void* g_lastUpdateModulePtr = nullptr;
    const void* g_lastUpdateObjectPtr = nullptr;
    const char* g_lastUpdateModuleClass = nullptr;

    struct DispatchRingEntry {
        const void* modulePtr;
        const void* objectPtr;
        unsigned    objectId;
        unsigned    frame;
        const char* className;
    };
    enum { DISPATCH_RING_SIZE = 32 };
    DispatchRingEntry g_dispatchRing[DISPATCH_RING_SIZE] = {};
    unsigned g_dispatchRingHead = 0;
}

// stdout/stderr already go to logcat (G64_RedirectStdioToLogcat).
void initLogConsole() {}

// ---------------------------------------------------------------------------
// WWDownload registry (std::string API) - no Windows registry on Android.
// ---------------------------------------------------------------------------
bool GetStringFromRegistry(std::string, std::string, std::string&) { return false; }
bool GetUnsignedIntFromRegistry(std::string, std::string, unsigned int&) { return false; }
bool SetStringInRegistry(std::string, std::string, std::string) { return false; }
bool SetUnsignedIntInRegistry(std::string, std::string, unsigned int) { return false; }

// ---------------------------------------------------------------------------
// WWDownload FTP patcher - online patch download is not supported.
// ---------------------------------------------------------------------------
Cftp::Cftp() {}
Cftp::~Cftp() {}

HRESULT CDownload::PumpMessages() { return E_FAIL; }
HRESULT CDownload::Abort() { return S_OK; }
HRESULT CDownload::DownloadFile(LPCSTR, LPCSTR, LPCSTR, LPCSTR, LPCSTR, LPCSTR, bool)
{
    if (Listener)
        Listener->OnError(DOWNLOADEVENT_COULDNOTCONNECT);
    return E_FAIL;
}
HRESULT CDownload::GetLastLocalFile(char* local_file, int maxlen)
{
    if (local_file && maxlen > 0) local_file[0] = '\0';
    return E_FAIL;
}

// ---------------------------------------------------------------------------
// RestClient (WinHTTP): no auth service available -> callers skip auth.
// ---------------------------------------------------------------------------
namespace RestClient
{
    Bool ensureGameToken() { return FALSE; }
}

// ---------------------------------------------------------------------------
// WorkerProcess (CreateProcess + job objects): cannot spawn workers.
// ---------------------------------------------------------------------------
WorkerProcess::WorkerProcess()
: m_processHandle(nullptr), m_readHandle(nullptr), m_jobHandle(nullptr), m_exitcode(0), m_isDone(false)
{
}
bool WorkerProcess::startProcess(UnicodeString) { m_isDone = true; m_exitcode = 1; return false; }
void WorkerProcess::update() {}
bool WorkerProcess::isRunning() const { return false; }
bool WorkerProcess::isDone() const { return m_isDone; }
DWORD WorkerProcess::getExitCode() const { return m_exitcode; }
AsciiString WorkerProcess::getStdOutput() const { return m_stdOutput; }
void WorkerProcess::kill() { m_isDone = true; }
bool WorkerProcess::fetchStdOutput() { return true; }

// ---------------------------------------------------------------------------
// AudibleSoundDefinitionClass (WWAudio/Miles). Only used by W3D sound render
// objects; game audio goes through SDLAudioManager instead.
// ---------------------------------------------------------------------------
static SimplePersistFactoryClass<AudibleSoundDefinitionClass, CHUNKID_SOUND_DEF> _G64AudibleSoundDefFactory;

AudibleSoundDefinitionClass::AudibleSoundDefinitionClass()
:   m_Priority(0.5F), m_Volume(1.0F), m_Pan(0.5F), m_LoopCount(1),
    m_DropOffRadius(40.0F), m_LogicalDropOffRadius(-1.0F), m_MaxVolRadius(20.0F),
    m_Is3D(true), m_Type(AudibleSoundClass::TYPE_SOUND_EFFECT), m_LogicalTypeMask(0),
    m_LogicalNotifyDelay(2), m_CreateLogical(false),
    m_AttenuationSphereColor(0, 0.75F, 0.75F), m_StartOffset(0), m_PitchFactor(1.0F)
{
}
uint32 AudibleSoundDefinitionClass::Get_Class_ID() const { return CLASSID_SOUND; }
void AudibleSoundDefinitionClass::Initialize_From_Sound(AudibleSoundClass*) {}
const PersistFactoryClass& AudibleSoundDefinitionClass::Get_Factory() const { return _G64AudibleSoundDefFactory; }
bool AudibleSoundDefinitionClass::Save(ChunkSaveClass&) { return true; }
bool AudibleSoundDefinitionClass::Load(ChunkLoadClass&) { return true; }
PersistClass* AudibleSoundDefinitionClass::Create() const { return W3DNEW AudibleSoundDefinitionClass; }
AudibleSoundClass* AudibleSoundDefinitionClass::Create_Sound(int) const { return nullptr; }
LogicalSoundClass* AudibleSoundDefinitionClass::Create_Logical() { return nullptr; }

#endif // !_WIN32

#ifndef _WIN32
// StackDump.cpp is x86-only; Debug.cpp still records stack addresses.
AsciiString g_LastErrorDump;
void FillStackAddresses(void** addresses, unsigned int count, unsigned int)
{
    for (unsigned int i = 0; i < count; ++i) addresses[i] = nullptr;
}
void StackDumpFromAddresses(void**, unsigned int, void (*)(const char*)) {}
#endif
