#include "qli_files_processor.h"
#include "qli_parser.h"

namespace qli {

namespace {

class FilesProcessorImpl : public FilesProcessor {
 public:
  FilesProcessorImpl(
    const std::shared_ptr<FileCollector>& fileCollection,
    const VisitorFactoryList<NonConst>& nonConstVistorFactories,
    const VisitorFactoryList<Const>& constVistorFactories,
    const std::shared_ptr<ProcessorResourceFactory>& processorResourceFactory)
  : fileCollection(fileCollection),
    nonConstVistorFactories(nonConstVistorFactories),
    constVistorFactories(constVistorFactories),
    processorResourceFactory(processorResourceFactory)
  {}


  virtual void processAllFiles(bool stopOnError) override {
    std::shared_ptr<qli::Parser> runner = qli::createParser();

    while (fileCollection->hasNext()) {

      at::FilePath path = fileCollection->get();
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
          if (stopOnError) {
            return;
          }
          continue;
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
                  return; // Terminate processing when errors occur.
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
                  return; // Terminate processing when errors occur.
                }
              }
            }
          }
        }
      }
    }
  }

  const std::shared_ptr<FileCollector> fileCollection;
  const VisitorFactoryList<NonConst> nonConstVistorFactories;
  const VisitorFactoryList<Const> constVistorFactories;
  const std::shared_ptr<ProcessorResourceFactory> processorResourceFactory;
};

} // anon namespace

std::shared_ptr<FilesProcessor> qli::createFilesProcessor(
  const std::shared_ptr<FileCollector>& fileCollection, 
  const VisitorFactoryList<NonConst>& nonConstVistorFactories, 
  const VisitorFactoryList<Const>& constVistorFactories,
  const std::shared_ptr<ProcessorResourceFactory>& processorResourceFactory)
{
  return std::shared_ptr<FilesProcessor>(
    new FilesProcessorImpl(
      fileCollection, 
      nonConstVistorFactories, 
      constVistorFactories, 
      processorResourceFactory));
}

}
