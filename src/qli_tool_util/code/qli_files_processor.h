
#if !defined(__QLI_TOOLS_QLI_FILES_PROCESSOR_H__)
#define __QLI_TOOLS_QLI_FILES_PROCESSOR_H__

#include "qli_file_collector.h"
#include "qli_model.h"
#include "csq_model.h"

#include <memory>
#include <list>

namespace qli {

class ProcessorFileTypeHandler {
public:
  /**
   * Returns true if the file was correctly parsed and processed (without errors).
   */
  virtual bool process(const at::FilePath& path) const = 0;

  /**
   * Returns true if the filename has the extension for this handler.
   */
  virtual bool can_handle(const at::FilePath& path) const = 0;
};

using ProcessorFileTypeHandlerList =
    std::list<std::shared_ptr<const ProcessorFileTypeHandler> >;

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
  const ProcessorFileTypeHandlerList::value_type& defaultHandler,
  const std::shared_ptr<const ProcessorFileTypeHandlerList>& handlerList);

/**
 * Returns a file type handler for QLI files.
 */
std::shared_ptr<ProcessorFileTypeHandler> createQliProcessorFileTypeHandler(
  const VisitorFactoryList<NonConst>& nonConstVistorFactories,
  const VisitorFactoryList<Const>& constVistoryFactories,
  const std::shared_ptr<ProcessorResourceFactory>& processorResourceFactory);

/**
 * Returns a file type handler for CSQ files.
 */
std::shared_ptr<ProcessorFileTypeHandler> createCsqProcessorFileTypeHandler(
  const std::shared_ptr<csq::VisitorFactoryList>& vistorFactories,
  const std::shared_ptr<ProcessorResourceFactory>& processorResourceFactory);

/**
 * Returns a file type handler for unknown file types.
 */
std::shared_ptr<ProcessorFileTypeHandler> createUnknownProcessorFileTypeHandler(
  const std::shared_ptr<ProcessorResourceFactory>& processorResourceFactory);

}  // namespace qli


#endif