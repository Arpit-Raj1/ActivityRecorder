#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unistd.h>
#include <vector>
#include "storage.hpp"

namespace fs = std::filesystem;
namespace ch = std::chrono;

fs::path getTempPath()
{
  std::random_device rd;

  fs::path tempPath;
  do
  {
    tempPath = fs::temp_directory_path() / ("ActivityRecorder-" + std::to_string(rd()));
  }
  while(!fs::create_directory(tempPath));

  return tempPath;
}

std::tm getLocalTimestamp(ch::system_clock::time_point now = ch::system_clock::now())
{
  std::time_t timestamp = ch::system_clock::to_time_t(now);
  const std::tm *local = std::localtime(&timestamp);

  return *local;
}

std::string getDate(tm currentTime = getLocalTimestamp())
{
  std::stringstream currentDate;
  currentDate << std::put_time(&currentTime, "%Y%m%d");

  return currentDate.str();
}

std::string getHour(tm currentTime = getLocalTimestamp())
{
  std::stringstream currentDate;
  currentDate << std::put_time(&currentTime, "%H");

  return currentDate.str();
}

const std::string getPeriodDirectoryName(tm &time, int period=1)
{
  int hh = time.tm_hour;
  for(int start = 0; start < 24; start+=period)
  {
    int end = std::min(24, start + period);

    if (hh >= start && hh < end)
    {
      std::stringstream currentInterval;
      std::string strStart = "";
      std::string strEnd = "";
      if (start < 10)
      {
        strStart += '0';
      }
      strStart += std::to_string(start);

      if (end < 10)
      {
        strEnd += '0';
      }
      strEnd += std::to_string(end);

      currentInterval << strStart << "-" <<strEnd;
      return currentInterval.str();
    }
  }

  return "";
}

void saveTextWritesContentToFile(const std::string &textFile, const std::string &text)
{
  fs::path tempPath = getTempPath();

  StorageManager storageManager = StorageManager{tempPath};
  bool result = storageManager.saveText(textFile, text);

  assert(result);


  fs::path filePath;

  for(auto const &dir_entry : fs::recursive_directory_iterator(tempPath/"data"))
  {
    if (dir_entry.path().filename() == textFile)
    {
      filePath = dir_entry;
      break;
    }
  }

  assert(fs::exists(filePath));

  std::ifstream file(filePath, std::ios::binary);
  if (!file.is_open())
  {
    std::cerr<<"failed to open "<< filePath <<"\n";
    assert(false);
  }
  else
  {
    std::string actual;
    std::getline(file, actual);
    assert(actual == text);
    file.close();
  }

  fs::remove_all(tempPath);
}

void saveTextAppendsContentToFile(const std::string &textFile, std::vector<std::string> &keyPresses)
{
  fs::path tempPath = getTempPath();
  StorageManager storageManager = StorageManager{tempPath};
  bool allDone = true;

  // To be implemented later
  // keyPresses = transform(keyPresses)

  for(auto &text : keyPresses)
  {
    bool result = storageManager.saveText(textFile, text);
    if (!result)
    {
      allDone = false;
    }
  }

  assert(allDone);

  fs::path filePath;

  for(auto const &dir_entry : fs::recursive_directory_iterator(tempPath/"data"))
  {
    if (dir_entry.path().filename() == textFile)
    {
      filePath = dir_entry;
      break;
    }
  }

  assert(fs::exists(filePath));

  std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open())
    {
      std::cerr<<"failed to open "<< filePath <<"\n";
      assert(false);
    }
    else
    {
      std::string actual;
      int index = 0;
      while(std::getline(file, actual))
      {
        assert(actual == keyPresses[index++]);
      }

      file.close();
    }

    fs::remove_all(tempPath);
}

void zeroPeriodInitiallization()
{
  std::string message;
  const std::string req_error = "timeSpan can't be 0 or less than 0.";

  fs::path tempPath = getTempPath();
  try{
    StorageManager storageManager = StorageManager(tempPath, ch::hours{0});
  } catch(const std::runtime_error &e)
  {
    message = e.what();
  }
  fs::remove_all(tempPath);
  assert(message == req_error);
}

void negativePeriodInitiallization(int period = -1)
{
  std::string message;
  const std::string req_error = "timeSpan can't be 0 or less than 0.";

  fs::path tempPath = getTempPath();
  try{
    StorageManager storageManager = StorageManager(tempPath, ch::hours{period});
  } catch(const std::runtime_error &e)
  {
    message = e.what();
  }
  fs::remove_all(tempPath);
  assert(message == req_error);
}


void positivePeriodInitiallization(int period = 1)
{
  fs::path tempPath = getTempPath();
  try{
    StorageManager storageManager = StorageManager(tempPath, ch::hours{period});
  } catch(const std::runtime_error &e)
  {
    fs::remove_all(tempPath);
    assert(false);
  }
  fs::remove_all(tempPath);
  assert(true);
}

void dateDirectoryCheck()
{
  fs::path tempPath = getTempPath();
  StorageManager storageManager = StorageManager(tempPath);

  const std::string textFile = "temp.txt";
  const std::string text = "temp";

  storageManager.saveText(textFile, text);

  const std::string expectedDate = getDate();

  bool directoryExists = fs::is_directory(tempPath / "data" / expectedDate);

  fs::remove_all(tempPath);
  assert(directoryExists);
}

void periodDirectoryCheck(int period = 1)
{
  fs::path tempPath = getTempPath();
  StorageManager storageManager = StorageManager(tempPath, ch::hours{period});

  const std::string textFile = "temp.txt";
  const std::string text = "temp";



  ch::system_clock::time_point now = ch::system_clock::now();

  storageManager.saveText(textFile, text);

  tm time = getLocalTimestamp(now);
  std::string hour = getHour(time);
  const std::string expectedDate = getDate(time);

  const std::string currentPeriodDirectoryName = getPeriodDirectoryName(time, period);

  bool fileExists = fs::exists(tempPath / "data" / expectedDate / currentPeriodDirectoryName / textFile);
  fs::remove_all(tempPath);
  assert(fileExists);
}

void rotationDayRollover()
{
  auto fakeNow = ch::system_clock::now();
  fs::path tempPath = getTempPath();

  const std::string fileName = "file.txt";
  StorageManager manager = StorageManager(tempPath, ch::hours{1}, [&fakeNow] {return fakeNow;});


  tm time1 = getLocalTimestamp(fakeNow);
  const std::string expectedDate1 = getDate(time1);
  const std::string PeriodDirectoryName1 = getPeriodDirectoryName(time1);

  manager.saveText(fileName, "");

  fakeNow += ch::hours{24};

  std::tm time2 = getLocalTimestamp(fakeNow);
  const std::string expectedDate2 = getDate(time2);
  const std::string PeriodDirectoryName2 = getPeriodDirectoryName(time2);

  manager.saveText(fileName, "");

  fs::path filePath1 = tempPath / "data" / expectedDate1 / PeriodDirectoryName1 / fileName;
  fs::path filePath2 = tempPath / "data" / expectedDate2 / PeriodDirectoryName2 / fileName;

  bool fileExist = fs::exists(filePath1) && fs::exists(filePath2);
  fs::remove_all(tempPath);

  assert(fileExist);
}


void rotationHourRollover()
{
  ch::year_month_day date{ch::year{2026}, ch::December, ch::day{11}};
  const auto localStart = ch::local_days{date} + ch::hours{14} + ch::minutes{59};
  auto fakeNow = ch::current_zone()->to_sys(localStart);

  fs::path tempPath = getTempPath();


  const std::string fileName = "file.txt";
  StorageManager manager = StorageManager(tempPath, ch::hours{1}, [&fakeNow] {return fakeNow;});

  manager.saveText(fileName, "");

  fakeNow += ch::minutes{1};
  manager.saveText(fileName, "");

  fs::path filePath1 = tempPath / "data" / "20261211" / "14-15" / fileName;
  fs::path filePath2 = tempPath / "data" / "20261211" / "15-16" / fileName;

  bool fileExist = fs::exists(filePath1) && fs::exists(filePath2);
  fs::remove_all(tempPath);

  assert(fileExist);
}


void rotationMidnightRollover()
{
  ch::year_month_day date{ch::year{2026}, ch::December, ch::day{11}};
  const auto localStart = ch::local_days{date} + ch::hours{23} + ch::minutes{59};
  auto fakeNow = ch::current_zone()->to_sys(localStart);

  fs::path tempPath = getTempPath();

  const std::string fileName = "file.txt";
  StorageManager manager = StorageManager(tempPath, ch::hours{1}, [&fakeNow] {return fakeNow;});


  tm time1 = getLocalTimestamp(fakeNow);
  const std::string expectedDate1 = getDate(time1);
  const std::string PeriodDirectoryName1 = getPeriodDirectoryName(time1);

  manager.saveText(fileName, "");

  fakeNow += ch::minutes{1};

  std::tm time2 = getLocalTimestamp(fakeNow);
  const std::string expectedDate2 = getDate(time2);
  const std::string PeriodDirectoryName2 = getPeriodDirectoryName(time2);

  manager.saveText(fileName, "");

  fs::path filePath1 = tempPath / "data" / "20261211" / "23-24" / fileName;
  fs::path filePath2 = tempPath / "data" / "20261212" / "00-01" / fileName;

  bool fileExist = fs::exists(filePath1) && fs::exists(filePath2);
  fs::remove_all(tempPath);

  assert(fileExist);
}


void rotationMissedPeriodRollover()
{
  ch::year_month_day date{ch::year{2026}, ch::December, ch::day{11}};
  const auto localStart = ch::local_days{date} + ch::hours{14} + ch::minutes{59};
  auto fakeNow = ch::current_zone()->to_sys(localStart);

  fs::path tempPath = getTempPath();

  const std::string fileName = "file.txt";
  StorageManager manager = StorageManager(tempPath, ch::hours{1}, [&fakeNow] {return fakeNow;});


  tm time1 = getLocalTimestamp(fakeNow);
  const std::string expectedDate1 = getDate(time1);
  const std::string PeriodDirectoryName1 = getPeriodDirectoryName(time1);

  manager.saveText(fileName, "");

  fakeNow += ch::hours{4};

  std::tm time2 = getLocalTimestamp(fakeNow);
  const std::string expectedDate2 = getDate(time2);
  const std::string PeriodDirectoryName2 = getPeriodDirectoryName(time2);

  manager.saveText(fileName, "");

  fs::path filePath1 = tempPath / "data" / "20261211" / "14-15" / fileName;
  fs::path filePath2 = tempPath / "data" / "20261211" / "18-19" / fileName;

  bool fileExist = fs::exists(filePath1) && fs::exists(filePath2);

  int total_dir = 0;
  for(auto &dir: fs::directory_iterator(tempPath / "data" / "20261211"))
  {
    total_dir++;
  }

  fs::remove_all(tempPath);

  assert(fileExist && total_dir == 2);
}


void rotationFiveHourPeriodRollover()
{
  ch::year_month_day date{ch::year{2026}, ch::December, ch::day{11}};
  const auto localStart = ch::local_days{date} + ch::hours{23} + ch::minutes{59};
  auto fakeNow = ch::current_zone()->to_sys(localStart);

  fs::path tempPath = getTempPath();

  const std::string fileName = "file.txt";
  StorageManager manager = StorageManager(tempPath, ch::hours{5}, [&fakeNow] {return fakeNow;});


  tm time1 = getLocalTimestamp(fakeNow);
  const std::string expectedDate1 = getDate(time1);
  const std::string PeriodDirectoryName1 = getPeriodDirectoryName(time1);

  manager.saveText(fileName, "");

  fakeNow += ch::minutes{1};

  std::tm time2 = getLocalTimestamp(fakeNow);
  const std::string expectedDate2 = getDate(time2);
  const std::string PeriodDirectoryName2 = getPeriodDirectoryName(time2);

  manager.saveText(fileName, "");

  fs::path filePath1 = tempPath / "data" / "20261211" / "20-24" / fileName;
  fs::path filePath2 = tempPath / "data" / "20261212" / "00-05" / fileName;

  bool fileExist = fs::exists(filePath1) && fs::exists(filePath2);
  fs::remove_all(tempPath);

  assert(fileExist);
}



int main()
{
  zeroPeriodInitiallization();
  negativePeriodInitiallization();
  positivePeriodInitiallization();

  dateDirectoryCheck();
  periodDirectoryCheck();
  periodDirectoryCheck(3);
  periodDirectoryCheck(5);

  rotationDayRollover();
  rotationHourRollover();
  rotationMidnightRollover();
  rotationMissedPeriodRollover();
  rotationFiveHourPeriodRollover();




  saveTextWritesContentToFile("text.txt", "text");
  std::vector<std::string> keyPresses = {"A", "B", "C", "D", "ENTER"};
  // saveTextAppendsContentToFile("text.txt", keyPresses);
}
