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

class StorageManager
{
  std::filesystem::path HOME;
  std::filesystem::path storageDirectory;
  std::filesystem::path dataDirectory;

  std::chrono::hours timeSpan{1};
  std::filesystem::path currentPeriodDirectory;
  std::chrono::system_clock::time_point currentPeriod;

  std::filesystem::path getHomeDirectory()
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

    return std::filesystem::path{buffer.data()};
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
    using namespace std::chrono;
    auto now = system_clock::now();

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

  bool directoryExists(std::filesystem::path &directory)
  {
    return std::filesystem::exists(directory);
  }

  void createDirectories(std::filesystem::path &directory)
  {
    std::filesystem::create_directories(directory);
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

    long span = std::chrono::duration_cast<std::chrono::seconds>(timeSpan).count();

    return (diff < span);
  }

  bool shouldRotate()
  {
    std::time_t currentTime = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::time_t time = std::chrono::system_clock::to_time_t(currentPeriod);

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

  std::filesystem::path getHourFolder()
  {
    std::time_t periodStart = std::chrono::system_clock::to_time_t(currentPeriod);
    std::time_t periodEnd = periodStart + std::chrono::duration_cast<std::chrono::seconds>(timeSpan).count();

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
      std::filesystem::path _storageDirectory = "ActivityRecorder",
      std::chrono::hours _timeSpan = std::chrono::hours{1})
      : timeSpan(_timeSpan)
  {
    if (timeSpan <= std::chrono::hours{0})
    {
      throw std::runtime_error("timeSpan cant be 0 or less than 0.");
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

    std::filesystem::path filePath = currentPeriodDirectory / fileName;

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
