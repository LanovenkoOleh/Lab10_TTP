#pragma once
#include "ReadingService.h"


class ReadingCommand {
public: virtual ~ReadingCommand() = default; virtual void execute() = 0;
};


class VerifyCommand : public ReadingCommand {
    ReadingService& service; int id;
public: VerifyCommand(ReadingService& s, int i) : service(s), id(i) {} void execute() override { service.verify(id); }
};


class ProcessCommand : public ReadingCommand {
    ReadingService& service; int id;
public: ProcessCommand(ReadingService& s, int i) : service(s), id(i) {} void execute() override { service.process(id); }
};


class RejectCommand : public ReadingCommand {
    ReadingService& service; int id;
public: RejectCommand(ReadingService& s, int i) : service(s), id(i) {} void execute() override { service.reject(id); }
};


class CommandInvoker {
public: void run(ReadingCommand& command) { command.execute(); }
};
