#include "TestFramework.h"

void runPhase4Tests(testfw::TestReport& report);
void runCircleRasterizerTests(testfw::TestReport& report);
void runCircleFitterTests(testfw::TestReport& report);
void runEllipseFitterTests(testfw::TestReport& report);
void runIntegrationTests(testfw::TestReport& report);

int main()
{
    testfw::TestReport report;

    runPhase4Tests(report);
    runCircleRasterizerTests(report);
    runCircleFitterTests(report);
    runEllipseFitterTests(report);
    runIntegrationTests(report);

    return report.summaryExitCode("Assignment Math, Algorithm & Integration Tests");
}
