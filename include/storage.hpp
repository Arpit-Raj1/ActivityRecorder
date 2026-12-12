#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#ifdef _WIN32
#include <Windows.h>
#include <processenv.h>
#include <vector>
#else
#include <pwd.h>
#include <unistd.h>
#endif

#include <fstream>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;
namespace ch = std::chrono;
using ClockReader = std::function<ch::system_clock::time_point()>;

class StorageManager
{
  fs::path HOME;
  fs::path storageDirectory;
  fs::path dataDirectory;

  ch::hours timeSpan{1};
  fs::path currentPeriodDirectory;
  ch::system_clock::time_point currentPeriod;

  ClockReader readClock;



  fs::path getHomeDirectory()
  {
#ifdef _WIN32
    DWORD bufferSize = GetEnvironmentVariableW(L"USERPROFILE", nullptr, 0);
    if (bufferSize == 0)
    {
      throw std::runtime_error("Could not read USERPROFILE");
    }
    std::vector<wchar_t> buffer(bufferSize);
    DWORD copied = GetEnvironmentVariableW(L"USERPROFILE", buffer.data(), bufferSize);

    if (copied == 0 || copied >= bufferSize)
    {
      throw std::runtime_error("Could not read USERPROFILE");
    }

    return fs::path{buffer.data()};
#else
    const char *home_env = std::getenv("HOME");

    if (!home_env || home_env[0] == '\0')
    {
      throw std::runtime_error("could not read HOME");
    }
    return home_env;

#endif
  }

  void updateCurrentPeriod()
  {
    using namespace ch;
    auto now = readClock();

    auto zone = current_zone();
    auto localNow = zone->to_local(now);

    auto midnight = floor<days>(localNow);
    auto elapsed = localNow - midnight;

    auto index = elapsed / timeSpan;

    auto localPeriod = local_time<system_clock::duration>{midnight + index * timeSpan};

    currentPeriod = zone->to_sys(localPeriod);
  }

  void updateCurrentPeriodDirectory()
  {
    currentPeriodDirectory = dataDirectory / getHourFolder();
  }

  bool directoryExists(fs::path &directory)
  {
    return fs::exists(directory);
  }

  void createDirectories(fs::path &directory)
  {
    fs::create_directories(directory);
  }

  void initialize()
  {
    createDirectories(currentPeriodDirectory);
  }

  bool isSameDate(time_t &currentTime, time_t &time)
  {
    std::stringstream currentDate;
    currentDate << std::put_time(std::localtime(&currentTime), "%Y%m%d");

    std::stringstream date;
    date << std::put_time(std::localtime(&time), "%Y%m%d");

    return date.str() == currentDate.str();
  }

  bool isSamePeriod(time_t &currentTime, time_t &time)
  {
    long diff = currentTime - time;
    if (diff < 0)
      return false;

    long span = ch::duration_cast<ch::seconds>(timeSpan).count();

    return (diff < span);
  }

  bool shouldRotate()
  {
    std::time_t currentTime = ch::system_clock::to_time_t(readClock());
    std::time_t time = ch::system_clock::to_time_t(currentPeriod);

    if (!isSameDate(currentTime, time))
    {
      return true;
    }

    else if (!isSamePeriod(currentTime, time))
    {
      return true;
    }

    return false;
  }

  fs::path getHourFolder()
  {
    std::time_t periodStart = ch::system_clock::to_time_t(currentPeriod);
    std::time_t periodEnd = periodStart + ch::duration_cast<ch::seconds>(timeSpan).count();

    std::stringstream ss;
    ss << std::put_time(std::localtime(&periodStart), "%Y%m%d/%H");

    if (!isSameDate(periodStart, periodEnd))
      ss << "-24";
    else
      ss << "-" << std::put_time(std::localtime(&periodEnd), "%H");

    return ss.str();
  }

  void rotate()
  {
    if (!shouldRotate())
      return;

    updateCurrentPeriod();
    updateCurrentPeriodDirectory();
  }

public:
  StorageManager(
      fs::path _storageDirectory = "ActivityRecorder",
      ch::hours _timeSpan = ch::hours{1},
      ClockReader _clock = ch::system_clock::now)
      : timeSpan(_timeSpan),
        readClock(_clock)
  {
    if (timeSpan <= ch::hours{0})
    {
      throw std::runtime_error("timeSpan can't be 0 or less than 0.");
    }
    HOME = getHomeDirectory();

    storageDirectory = HOME / _storageDirectory;

    dataDirectory = storageDirectory / "data";

    updateCurrentPeriod();

    updateCurrentPeriodDirectory();
  }

  bool saveText(const std::string &fileName, const std::string &text)
  {
    rotate();
    initialize();

    fs::path filePath = currentPeriodDirectory / fileName;

    std::ofstream file(filePath, std::ios::app);
    if (!file)
    {
      std::cerr << "Could not open " << filePath << "\n";
      return 0;
    }

    file << text;

    return 1;
  }
};
