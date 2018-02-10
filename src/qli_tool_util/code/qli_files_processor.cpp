#include "qli_files_processor.h"
#include "qli_parser.h"
#include "csq_model.h"
#include "csq_parser.h"

namespace qli {

namespace {

/**
 * Processor handler for QLI files.
 */
class QliProcessorFileTypeHandler : public ProcessorFileTypeHandler {
public:
  QliProcessorFileTypeHandler(
    const VisitorFactoryList<NonConst>& nonConstVistorFactories,
    const VisitorFactoryList<Const>& constVistorFactories,
    const std::shared_ptr<ProcessorResourceFactory>& processorResourceFactory)
    : nonConstVistorFactories(nonConstVistorFactories),
      constVistorFactories(constVistorFactories),
      processorResourceFactory(processorResourceFactory)
  {}

  bool process(const at::FilePath& path) const override {
    std::shared_ptr<ProcessorResource> resources =
      processorResourceFactory->newProcessorResource(path.StlString());

    const std::string& filename = resources->filename();
    std::istream& input = resources->inputStream();
    std::ostream& errors = resources->errorOutStream();

    if (input) {
      std::shared_ptr<qli::QliProgram> prog(
        runner->parse(input, filename, errors));

      resources->parseResult(prog);

      if (prog->has_errors()) {
        return false;
      }

      if (nonConstVistorFactories || constVistorFactories) {
        QliExecutor executor{ prog };

        // Process the file for non-const run.
        if (nonConstVistorFactories) {
          for (auto& visitorFactory : *nonConstVistorFactories) {
            if (visitorFactory) {
              auto visitor = visitorFactory->create(resources, &executor);
              bool hasSucceeded = executor.runProgram(visitor.get());
              if (!hasSucceeded) {
                return false; // Terminate processing when errors occur.
              }
            }
          }
        }

        // Process the file for const run.
        if (constVistorFactories) {
          for (auto& visitorFactory : *constVistorFactories) {
            if (visitorFactory) {
              auto visitor = visitorFactory->create(resources, &executor);
              bool hasSucceeded = executor.runProgram(visitor.get());
              if (!hasSucceeded) {
                return false; // Terminate processing when errors occur.
              }
            }
          }
        }
      }
      return true;
    }
    return false;  // Empty or non existant file.
  }

  virtual bool can_handle(const at::FilePath& path) const override {
    // Files that have a QLI extension.
    return path.Match("*.[Qq][Ll][Ii]");
  }

private:
  const VisitorFactoryList<NonConst> nonConstVistorFactories;
  const VisitorFactoryList<Const> constVistorFactories;
  const std::shared_ptr<ProcessorResourceFactory> processorResourceFactory;
  const std::shared_ptr<qli::Parser> runner = qli::createParser();
};

/**
 * Processor handler for CSQ files.
 */
class CsqProcessorFileTypeHandler : public ProcessorFileTypeHandler {
public:
  CsqProcessorFileTypeHandler(
    const std::shared_ptr<csq::VisitorFactoryList>& vistorFactories,
    const std::shared_ptr<ProcessorResourceFactory>& processorResourceFactory)
    : vistorFactories(vistorFactories), 
      processorResourceFactory(processorResourceFactory)
  {}

  bool process(const at::FilePath& path) const override {
    std::shared_ptr<ProcessorResource> resources =
      processorResourceFactory->newProcessorResource(path.StlString());

    const std::string& filename = resources->filename();
    std::istream& input = resources->inputStream();
    std::ostream& errors = resources->errorOutStream();

    if (input) {

      std::shared_ptr<csq::Parser> parser = csq::createParser();

      std::shared_ptr<csq::CsqProgram> prog(
        parser->parse(input, filename, errors));

      resources->parseResult(prog);

      if (prog->has_errors()) {
        return false;
      }

      // Process the file.
      if (vistorFactories) {
        for (auto& visitorFactory : *vistorFactories) {
          if (visitorFactory) {
            auto visitor = visitorFactory->create(*prog, resources);
            bool hasSucceeded = prog->run(visitor.get());
            if (!hasSucceeded) {
              return false; // Terminate processing when errors occur.
            }
          }
        }
      }
      return true;
    }
    return false;  // Empty or non existant file.
  }

  virtual bool can_handle(const at::FilePath& path) const override {
    // Files that have a CSQ extension.
    return path.Match("*.[Cc][Ss][Qq]");
  }

  const std::shared_ptr<csq::VisitorFactoryList> vistorFactories;
  const std::shared_ptr<ProcessorResourceFactory> processorResourceFactory;
};

/**
 * Processor handler for CSQ files.
 */
class UnknownProcessorFileTypeHandler : public ProcessorFileTypeHandler {
public:
  UnknownProcessorFileTypeHandler(
    const std::shared_ptr<ProcessorResourceFactory>& processorResourceFactory)
    : processorResourceFactory(processorResourceFactory)
  {}

  bool process(const at::FilePath& path) const override {
    std::shared_ptr<ProcessorResource> resources =
      processorResourceFactory->newProcessorResource(path.StlString());

    const std::string& filename = resources->filename();
    std::ostream& errors = resources->errorOutStream();

    errors << filename << ": unsupported file.\n";

    return true;  // Empty or non existant file.
  }

  virtual bool can_handle(const at::FilePath& path) const override {
    // This can't handle any file type.
    return false;
  }

  const std::shared_ptr<csq::VisitorFactoryList> vistorFactories;
  const std::shared_ptr<ProcessorResourceFactory> processorResourceFactory;
};

class FilesProcessorImpl : public FilesProcessor {
public:
  FilesProcessorImpl(
    const std::shared_ptr<FileCollector>& fileCollection,
    const ProcessorFileTypeHandlerList::value_type& defaultHandler,
    const std::shared_ptr<const ProcessorFileTypeHandlerList> handlerList)
    : fileCollection(fileCollection),
      defaultHandler(defaultHandler),
      handlerList(handlerList)
  {
    AT_Assert(defaultHandler != nullptr);  // defaultHandler must always be supplied.
  }

  std::shared_ptr<const ProcessorFileTypeHandler> findHandler(const at::FilePath& path) {
    for (auto handler : *handlerList) {
      if (handler->can_handle(path)) {
        return handler;
      }
    }
    return defaultHandler;
  }

  virtual void processAllFiles(bool stopOnError) override {
    std::shared_ptr<qli::Parser> runner = qli::createParser();

    while (fileCollection->hasNext()) {
      at::FilePath path = fileCollection->get();

      std::shared_ptr<const ProcessorFileTypeHandler> handler = findHandler(path);

      AT_Assert(handler != nullptr);

      bool success = handler->process(path);

      if (!success) {
        if (stopOnError) {
          return;
        }
      }
    }
  }

  const std::shared_ptr<FileCollector> fileCollection;
  const ProcessorFileTypeHandlerList::value_type defaultHandler;
  const std::shared_ptr<const ProcessorFileTypeHandlerList> handlerList;
};

} // anon namespace

std::shared_ptr<ProcessorFileTypeHandler> createQliProcessorFileTypeHandler(
  const VisitorFactoryList<NonConst>& nonConstVistorFactories,
  const VisitorFactoryList<Const>& constVistoryFactories,
  const std::shared_ptr<ProcessorResourceFactory>& processorResourceFactory) {
  return std::shared_ptr<ProcessorFileTypeHandler>(new QliProcessorFileTypeHandler(
    nonConstVistorFactories, constVistoryFactories, processorResourceFactory));
}

std::shared_ptr<ProcessorFileTypeHandler> createCsqProcessorFileTypeHandler(
  const std::shared_ptr<csq::VisitorFactoryList>& vistorFactories,
  const std::shared_ptr<ProcessorResourceFactory>& processorResourceFactory) {
  return std::shared_ptr<ProcessorFileTypeHandler>(
    new CsqProcessorFileTypeHandler(vistorFactories, processorResourceFactory));
}

std::shared_ptr<ProcessorFileTypeHandler> createUnknownProcessorFileTypeHandler(
  const std::shared_ptr<ProcessorResourceFactory>& processorResourceFactory) {
  return std::shared_ptr<ProcessorFileTypeHandler>(
    new UnknownProcessorFileTypeHandler(processorResourceFactory));
}

std::shared_ptr<FilesProcessor> qli::createFilesProcessor(
  const std::shared_ptr<FileCollector>& fileCollection,
  const ProcessorFileTypeHandlerList::value_type& defaultHandler,
  const std::shared_ptr<const ProcessorFileTypeHandlerList>& handlerList)
{
  return std::shared_ptr<FilesProcessor>(
    new FilesProcessorImpl(fileCollection, defaultHandler, handlerList));
}

}
