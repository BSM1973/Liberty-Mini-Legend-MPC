import XCTest
final class RegistrationUITests: XCTestCase {
    func testInstalledExtensionDiscoveryAndInstantiation() {
        let app = XCUIApplication()
        app.launch()
        let button = app.buttons["verifyAudioUnit"]
        XCTAssertTrue(button.waitForExistence(timeout: 20))
        button.tap()
        let result = app.staticTexts["registrationStatus"]
        let success = NSPredicate(format: "label == %@", "PASS AUv3 registration")
        let expectation = XCTNSPredicateExpectation(predicate: success, object: result)
        XCTAssertEqual(XCTWaiter.wait(for: [expectation], timeout: 45), .completed,
                       "Registration result: \(result.label)")
    }
}
