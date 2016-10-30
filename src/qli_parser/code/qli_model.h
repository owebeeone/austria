

#if !defined(__QLI_QLI_MODEL_H__)
#define __QLI_QLI_MODEL_H__

#include <cmath>
#include <functional>
#include <memory>
#include <unordered_map>
#include <tuple>

namespace qli {

class Instruction {

};

class RemCommentInstruction : public Instruction
{
  public:
};

class Circle : public Instruction {
public:

  Expression radius;
  Expression start_angle;
  Expression angle_range;
  Expression speed;
};

class VectorPosition : public Instruction { public: };
class QuoteComment : public Instruction { public: };
class NeedleOn : public Instruction { public: };
class NeedleOff : public Instruction { public: };
class NoOperation : public Instruction { public: };
class Label : public Instruction { public: };
class ClearSequence : public Instruction { public: };
class VectorMotion : public Instruction { public: };
class VectorSequenceEnd : public Instruction { public: };
class Begin : public Instruction { public: };
class AfterMove : public Instruction { public: };
class End : public Instruction { public: };
class WW : public Instruction { public: };
class AN : public Instruction { public: };
class AssignVariable : public Instruction { public: };
class EmptyLine : public Instruction { public: };
class UnicodeBom : public Instruction { public: };


class QliProgram {

};

} // namespace qli

#endif //!defined(__QLI_QLI_MODEL_H__)
