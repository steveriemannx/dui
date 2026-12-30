#ifndef UI_UTILS_PROCESS_SINGLETON_H_
#define UI_UTILS_PROCESS_SINGLETON_H_

#include "dui/dui_defs.h"

#include <vector>
#include <string>
#include <functional>
#include <thread>
#include <atomic>
#include <memory>

namespace ui
{
/** Callback for cross-process singleton control
 * @param [in] argumentList Argument list of the newly launched process (transferred to the running process via inter-process communication)
 */
typedef std::function<void (const std::vector<std::string>& argumentList)> OnAlreadyRunningAppRelaunchEvent;

/** Implementation of a cross-process singleton (abstract base class)
*  1. An application is identified by its application name; only one instance among multiple processes with the same name may run;
*  2. A newly launched process can send its launch arguments to the running instance (SendArgumentsToExistingInstance);
*  3. The running instance registers a callback via StartListener() to receive launch arguments from subsequent processes;
*  4. The specific communication mechanism is implemented by platform-derived classes (Windows/Linux/macOS).
*/
class DUI_API ProcessSingleton
{
protected:
    explicit ProcessSingleton(const std::string& strAppName);
    ProcessSingleton(const ProcessSingleton&) = delete;
    ProcessSingleton& operator=(const ProcessSingleton&) = delete;

public:
    virtual ~ProcessSingleton();

    /** Creates an instance (creates the corresponding derived-class object for the current build platform)
    * @param [in] strAppName String identifying an application; identical identifiers are treated as the same application
    * @return Returns the created singleton object; returns null if strAppName is empty
    * @note May throw an exception if initializing platform components fails
    */
    static std::unique_ptr<ProcessSingleton> Create(const std::string& strAppName);

public:
    /** Whether another process is running
    * @return Returns true if another instance is already running, false if this is the first instance
    */
    bool IsAnotherInstanceRunning();

    /** Sends arguments to an already existing process
    * @param [in] vecArgs List of arguments to send; a single item is at most 1024 bytes, total data length is at most 4096 bytes
    * @return Returns true if sending succeeded, otherwise false (for example, the peer is not listening or the data is too long)
    */
    bool SendArgumentsToExistingInstance(const std::vector<std::string>& vecArgs);

    /** Sets the callback for new-process relaunch events and starts a listener thread to receive launch events from other processes
    * @param [in] fnCallback Callback function used to receive launch arguments of newly launched processes
    * @note May only be called once; repeated calls return immediately
    */
    void StartListener(OnAlreadyRunningAppRelaunchEvent fnCallback);

protected:
    /** Initializes functional components
    */
    virtual void InitializePlatformComponents() = 0;

    /** Cleans up functional components
    */
    virtual void CleanupPlatformComponents() = 0;

    /** Checks whether another process is running (platform implementation)
    * @return Returns true if another instance is already running, otherwise false
    */
    virtual bool PlatformCheckInstance() = 0;

    /** Sends data to an already running process (platform implementation)
    * @param [in] strData Serialized protocol data
    * @return Returns true if sending succeeded, otherwise false
    */
    virtual bool PlatformSendData(const std::string& strData) = 0;

    /** Listens for launch events of other processes (platform implementation; loops in the listener thread until m_bRunning becomes false)
    */
    virtual void PlatformListen() = 0;

protected:    
    /** Logs an error
    * @param [in] strMessage Error message content
    */
    void LogError(const std::string& strMessage);

    /** A new process has launched; parses the arguments and notifies the caller via callback
    * @param [in] args Argument list of the newly launched process
    */
    void OnAlreadyRunningAppRelaunch(const std::vector<std::string>& args);

protected:
    /** String identifying an application; identical identifiers are treated as the same application
    */
    std::string m_strAppName;

    /** Listener thread for process launch events
    */
    std::thread m_thListener;

    /** Whether running
    */
    std::atomic<bool> m_bRunning;

private:

    /** Callback for new-process relaunch events, used to receive launch arguments of newly launched processes
    */
    OnAlreadyRunningAppRelaunchEvent m_fnCallback;
};

}

#endif // UI_UTILS_PROCESS_SINGLETON_H_
