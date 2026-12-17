#pragma once
#include <thread>
#include <mutex>
#include <condition_variable>
#include <deque>
#include <functional>
// Managed queue: workers never own UI state; payloads carry immutable snapshots.
class PdfWorker {
  std::mutex mutex_;
  std::condition_variable cv_,idle_;
  std::deque<std::function<void()>> jobs_;
  bool stopped_=false,busy_=false;
  std::thread thread_;
public:
  PdfWorker():thread_([this]{
    for(;;){std::function<void()> job;
      {std::unique_lock<std::mutex> l(mutex_);cv_.wait(l,[this]{return stopped_||!jobs_.empty();});if(stopped_&&jobs_.empty())break;job=std::move(jobs_.front());jobs_.pop_front();busy_=true;}
      try{job();}catch(...){} // Jobs report failures in their completion payloads.
      {std::lock_guard<std::mutex> l(mutex_);busy_=false;if(jobs_.empty())idle_.notify_all();}
    }
  }){}
  ~PdfWorker(){Shutdown();}
  void Submit(std::function<void()> job){std::lock_guard<std::mutex> l(mutex_);if(!stopped_){jobs_.push_back(std::move(job));cv_.notify_one();}}
  void Cancel(){std::lock_guard<std::mutex> l(mutex_);jobs_.clear();if(!busy_)idle_.notify_all();}
  void Drain(){std::unique_lock<std::mutex> l(mutex_);idle_.wait(l,[this]{return jobs_.empty()&&!busy_;});}
  void Shutdown(){{std::lock_guard<std::mutex> l(mutex_);stopped_=true;jobs_.clear();cv_.notify_all();}if(thread_.joinable())thread_.join();}
};
