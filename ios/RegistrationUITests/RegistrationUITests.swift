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
    func testInstalledExtensionMIDIAudio() {
        let app = XCUIApplication()
        app.launch()
        let verify = app.buttons["verifyAudioUnit"]
        XCTAssertTrue(verify.waitForExistence(timeout: 20))
        verify.tap()
        let reg = app.staticTexts["registrationStatus"]
        let registration = XCTNSPredicateExpectation(predicate: NSPredicate(format: "label == %@", "PASS AUv3 registration"), object: reg)
        XCTAssertEqual(XCTWaiter.wait(for: [registration], timeout: 45), .completed, reg.label)
        app.buttons["verifyMIDI"].tap()
        let result = app.staticTexts["midiStatus"]
        let ready = XCTNSPredicateExpectation(predicate: NSPredicate(format: "label == %@ OR label BEGINSWITH %@", "PASS AUv3 MIDI audio", "FAIL"), object: result)
        XCTAssertEqual(XCTWaiter.wait(for: [ready], timeout: 180), .completed, result.label)
        XCTAssertEqual(result.label, "PASS AUv3 MIDI audio")
    }
    func testInstalledExtensionAutomationAudio() {
        let app = XCUIApplication()
        app.launch()
        let verify = app.buttons["verifyAudioUnit"]
        XCTAssertTrue(verify.waitForExistence(timeout: 20))
        verify.tap()
        let reg = app.staticTexts["registrationStatus"]
        let registration = XCTNSPredicateExpectation(predicate: NSPredicate(format: "label == %@", "PASS AUv3 registration"), object: reg)
        XCTAssertEqual(XCTWaiter.wait(for: [registration], timeout: 45), .completed, reg.label)
        app.buttons["verifyAutomation"].tap()
        let result = app.staticTexts["automationStatus"]
        let ready = XCTNSPredicateExpectation(predicate: NSPredicate(format: "label == %@ OR label BEGINSWITH %@", "PASS AUv3 automation audio", "FAIL"), object: result)
        XCTAssertEqual(XCTWaiter.wait(for: [ready], timeout: 180), .completed, result.label)
        XCTAssertEqual(result.label, "PASS AUv3 automation audio")
    }
    func testInstalledExtensionFactoryPresets() {
        let app = XCUIApplication()
        app.launch()
        let verify = app.buttons["verifyAudioUnit"]
        XCTAssertTrue(verify.waitForExistence(timeout: 20))
        verify.tap()
        let reg = app.staticTexts["registrationStatus"]
        let registration = XCTNSPredicateExpectation(predicate: NSPredicate(format: "label == %@", "PASS AUv3 registration"), object: reg)
        XCTAssertEqual(XCTWaiter.wait(for: [registration], timeout: 45), .completed, reg.label)
        app.buttons["verifyPresets"].tap()
        let result = app.staticTexts["presetStatus"]
        let ready = XCTNSPredicateExpectation(predicate: NSPredicate(format: "label == %@ OR label BEGINSWITH %@", "PASS 201 AUv3 factory presets", "FAIL"), object: result)
        XCTAssertEqual(XCTWaiter.wait(for: [ready], timeout: 180), .completed, result.label)
        XCTAssertEqual(result.label, "PASS 201 AUv3 factory presets")
    }
}
