
#if !defined(__QLI_QLI_FILES_PROCESSOR_H__)
#define __QLI_QLI_FILES_PROCESSOR_H__

#include "qli_file_collector.h"
#include "qli_model.h"

#include <memory>

namespace qli {


class ProcessorResourceFactory {
 public:
  virtual ~ProcessorResourceFactory() {}

  virtual std::shared_ptr<ProcessorResource> newProcessorResource(
    const std::string& filename) = 0;
};

class FilesProcessor {
public:
  virtual ~FilesProcessor() {}

  virtual void processAllFiles(bool stopOnError = false) = 0;
};

template <typename T>
using VisitorFactoryListImpl = 
    std::list<std::shared_ptr<VisitorFactory<T>>>;

template <typename T>
using VisitorFactoryList = 
    std::shared_ptr<VisitorFactoryListImpl<T>>;

// Create a FilesProcessor.
std::shared_ptr<FilesProcessor> createFilesProcessor(
  const std::shared_ptr<FileCollector>& fileCollection,
  const VisitorFactoryList<NonConst>& nonConstVistoryFactories,
  const VisitorFactoryList<Const>& constVistoryFactories,
  const std::shared_ptr<ProcessorResourceFactory>& processorResourceFactory);
}  // namespace qli


#endif