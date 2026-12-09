# GoogleTest формирует списки тестов до подключения этого файла.
foreach(testName IN LISTS basicTests)
    set_tests_properties("${testName}" PROPERTIES LABELS "Interpreter;InterpreterBasic")
endforeach()
foreach(testName IN LISTS advancedTests)
    set_tests_properties("${testName}" PROPERTIES LABELS "Interpreter;InterpreterAdvanced")
endforeach()
