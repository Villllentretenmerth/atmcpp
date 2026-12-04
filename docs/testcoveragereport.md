```text
$ ctest --test-dir build --output-on-failure --verbose
UpdateCTestConfiguration  from :/atmcpp/build/DartConfiguration.tcl
Test project /atmcpp/build
Constructing a list of tests
Done constructing a list of tests
Updating test list for fixtures
Added 0 tests to meet fixture requirements
Checking test dependency graph...
Checking test dependency graph end
test 1
    Start 1: atm_tests

1: Test command: /atmcpp/build/atm_tests
1: Working Directory: /atmcpp/build
1: Test timeout computed to be: 10000000
1: Running main() from /usr/src/googletest/googletest/src/gtest_main.cc
1: [==========] Running 33 tests from 5 test suites.
1: [----------] Global test environment set-up.
1: [----------] 6 tests from User
1: [ RUN      ] User.IsValidCardNumber
1: [       OK ] User.IsValidCardNumber (0 ms)
1: [ RUN      ] User.IsValidPin
1: [       OK ] User.IsValidPin (0 ms)
1: [ RUN      ] User.MaskedCard
1: [       OK ] User.MaskedCard (0 ms)
1: [ RUN      ] User.FailedAttemptsBlockCard
1: [       OK ] User.FailedAttemptsBlockCard (0 ms)
1: [ RUN      ] User.ResetFailedAttempts
1: [       OK ] User.ResetFailedAttempts (0 ms)
1: [ RUN      ] User.UnblockClearsAttempts
1: [       OK ] User.UnblockClearsAttempts (0 ms)
1: [----------] 6 tests from User (0 ms total)
1:
1: [----------] 10 tests from Atmstmach
1: [ RUN      ] Atmstmach.StartsInMainMenu
1: [       OK ] Atmstmach.StartsInMainMenu (0 ms)
1: [ RUN      ] Atmstmach.AcceptsOnlyLegalTransitions
1: [       OK ] Atmstmach.AcceptsOnlyLegalTransitions (0 ms)
1: [ RUN      ] Atmstmach.InsertCardTransitionsToCardInserted
1: [       OK ] Atmstmach.InsertCardTransitionsToCardInserted (0 ms)
1: [ RUN      ] Atmstmach.PinCorrectTransitionsToAuthenticated
1: [       OK ] Atmstmach.PinCorrectTransitionsToAuthenticated (0 ms)
1: [ RUN      ] Atmstmach.PinIncorrectStaysInCardInserted
1: [       OK ] Atmstmach.PinIncorrectStaysInCardInserted (0 ms)
1: [ RUN      ] Atmstmach.BlockedAfterExhaustedAttempts
1: [       OK ] Atmstmach.BlockedAfterExhaustedAttempts (0 ms)
1: [ RUN      ] Atmstmach.EjectFromBlockedReturnsToMainMenu
1: [       OK ] Atmstmach.EjectFromBlockedReturnsToMainMenu (0 ms)
1: [ RUN      ] Atmstmach.EjectFromAuthenticatedReturnsToMainMenu
1: [       OK ] Atmstmach.EjectFromAuthenticatedReturnsToMainMenu (0 ms)
1: [ RUN      ] Atmstmach.AdminLoginLogoutCycle
1: [       OK ] Atmstmach.AdminLoginLogoutCycle (0 ms)
1: [ RUN      ] Atmstmach.InvalidTransitionThrows
1: [       OK ] Atmstmach.InvalidTransitionThrows (0 ms)
1: [----------] 10 tests from Atmstmach (0 ms total)
1:
1: [----------] 6 tests from Pinhasher
1: [ RUN      ] Pinhasher.HashFormat
1: [       OK ] Pinhasher.HashFormat (42 ms)
1: [ RUN      ] Pinhasher.VerifyAcceptsCorrectPin
1: [       OK ] Pinhasher.VerifyAcceptsCorrectPin (81 ms)
1: [ RUN      ] Pinhasher.VerifyRejectsWrongPin
1: [       OK ] Pinhasher.VerifyRejectsWrongPin (80 ms)
1: [ RUN      ] Pinhasher.VerifyRejectsTamperedHash
1: [       OK ] Pinhasher.VerifyRejectsTamperedHash (82 ms)
1: [ RUN      ] Pinhasher.VerifyRejectsMalformedHash
1: [       OK ] Pinhasher.VerifyRejectsMalformedHash (0 ms)
1: [ RUN      ] Pinhasher.HashUsesRandomSalt
1: [       OK ] Pinhasher.HashUsesRandomSalt (83 ms)
1: [----------] 6 tests from Pinhasher (368 ms total)
1:
1: [----------] 2 tests from SHA256
1: [ RUN      ] SHA256.KnownAnswerForEmptyString
1: [       OK ] SHA256.KnownAnswerForEmptyString (0 ms)
1: [ RUN      ] SHA256.KnownAnswerForAbc
1: [       OK ] SHA256.KnownAnswerForAbc (0 ms)
1: [----------] 2 tests from SHA256 (0 ms total)
1:
1: [----------] 9 tests from BankService
1: [ RUN      ] BankService.DepositRejectsInvalidAmount
1: [       OK ] BankService.DepositRejectsInvalidAmount (0 ms)
1: [ RUN      ] BankService.DepositSuccessAddsMoney
1: [       OK ] BankService.DepositSuccessAddsMoney (0 ms)
1: [ RUN      ] BankService.DepositUnknownAccount
1: [       OK ] BankService.DepositUnknownAccount (0 ms)
1: [ RUN      ] BankService.WithdrawRejectsInvalidAmount
1: [       OK ] BankService.WithdrawRejectsInvalidAmount (0 ms)
1: [ RUN      ] BankService.WithdrawSuccess
1: [       OK ] BankService.WithdrawSuccess (0 ms)
1: [ RUN      ] BankService.WithdrawNotEnoughMoney
1: [       OK ] BankService.WithdrawNotEnoughMoney (0 ms)
1: [ RUN      ] BankService.WithdrawUnknownAccount
1: [       OK ] BankService.WithdrawUnknownAccount (0 ms)
1: [ RUN      ] BankService.MyAccountsReturnsOnlyOwnAccounts
1: [       OK ] BankService.MyAccountsReturnsOnlyOwnAccounts (0 ms)
1: [ RUN      ] BankService.HistoryReturnsOperations
1: [       OK ] BankService.HistoryReturnsOperations (0 ms)
1: [----------] 9 tests from BankService (0 ms total)
1:
1: [----------] Global test environment tear-down
1: [==========] 33 tests from 5 test suites ran. (369 ms total)
1: [  PASSED  ] 33 tests.
1/1 Test #1: atm_tests ........................   Passed    0.38 sec

100% tests passed, 0 tests failed out of 1

Total Test time (real) =   0.39 sec

$ gcovr -r . --filter 'src/(obj|finstmach|hashing|bank_rules/bank_service)'
------------------------------------------------------------------------------
                           GCC Code Coverage Report
Directory: .
------------------------------------------------------------------------------
File                                       Lines    Exec  Cover   Missing
------------------------------------------------------------------------------
src/bank_rules/bank_service.cpp               27      26    96%   21
src/finstmach/atmstates.cpp                   41      38    92%   35-37
src/hashing/PINtohash.cpp                     48      47    97%   50
src/hashing/SHA256.cpp                        68      68   100%
src/obj/account.h                              7       7   100%
src/obj/user.cpp                              25      24    96%   24
------------------------------------------------------------------------------
TOTAL                                        216     210    97%
------------------------------------------------------------------------------
```