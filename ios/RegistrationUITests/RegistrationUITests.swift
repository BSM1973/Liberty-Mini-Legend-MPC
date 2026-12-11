import XCTest
final class RegistrationUITests: XCTestCase {
    func testStandaloneLocalEngineProducesAudioWithoutExtensionDiscovery() {
        let app = XCUIApplication()
        app.launchArguments = ["-MLLocalEngineDiagnostics"]
        app.launch()
        let verify = app.buttons["verifyAudioUnit"]
        XCTAssertTrue(verify.waitForExistence(timeout: 20))
        verify.tap()
        let result = app.staticTexts["registrationStatus"]
        let registration = XCTNSPredicateExpectation(predicate: NSPredicate(format:"label == %@", "PASS standalone engine"), object:result)
        XCTAssertEqual(XCTWaiter.wait(for:[registration],timeout:45),.completed,result.label)
        app.buttons["verifyMIDI"].tap()
        let audio=app.staticTexts["midiStatus"]
        let ready=XCTNSPredicateExpectation(predicate:NSPredicate(format:"label == %@ OR label BEGINSWITH %@", "PASS AUv3 MIDI audio","FAIL"),object:audio)
        XCTAssertEqual(XCTWaiter.wait(for:[ready],timeout:180),.completed,audio.label)
        XCTAssertEqual(audio.label,"PASS AUv3 MIDI audio")
        app.buttons["verifyPresets"].tap()
        let presets=app.staticTexts["presetStatus"]
        XCTAssertEqual(XCTWaiter.wait(for:[XCTNSPredicateExpectation(predicate:NSPredicate(format:"label == %@", "PASS 201 AUv3 factory presets"),object:presets)],timeout:180),.completed,presets.label)
    }
    func testInstalledExtensionDiscoveryAndInstantiation() {
        let app = XCUIApplication()
        app.launchArguments.append("-MLDiagnostics")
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
        app.launchArguments.append("-MLDiagnostics")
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
        app.launchArguments.append("-MLDiagnostics")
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
        app.launchArguments.append("-MLDiagnostics")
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
    func testFactoryPresetBrowserSearchAndSelection() {
        let app = XCUIApplication()
        app.launchArguments.append("-MLDiagnostics")
        app.launch()
        let verify = app.buttons["verifyAudioUnit"]
        XCTAssertTrue(verify.waitForExistence(timeout: 20))
        verify.tap()
        let reg = app.staticTexts["registrationStatus"]
        let registration = XCTNSPredicateExpectation(predicate: NSPredicate(format: "label == %@", "PASS AUv3 registration"), object: reg)
        XCTAssertEqual(XCTWaiter.wait(for: [registration], timeout: 45), .completed, reg.label)
        app.buttons["openPresetBrowser"].tap()
        let count = app.staticTexts["presetCount"]
        XCTAssertTrue(count.waitForExistence(timeout: 15))
        XCTAssertEqual(count.label, "201 / 201 sons")
        app.buttons["presetFamily_1"].tap()
        XCTAssertEqual(count.label, "40 / 201 sons")
        app.buttons["presetFamily_-1"].tap()
        let search = app.textFields["presetSearch"]
        search.tap()
        search.typeText("Walnut Lead")
        XCTAssertEqual(count.label, "1 / 201 sons")
        let finish = app.buttons["finishPresetSearch"]
        XCTAssertTrue(finish.waitForExistence(timeout: 10))
        finish.tap()
        let row = app.buttons["factoryPreset_2"]
        XCTAssertTrue(row.waitForExistence(timeout: 10))
        let hittable = XCTNSPredicateExpectation(predicate: NSPredicate(format: "hittable == true"), object: row)
        XCTAssertEqual(XCTWaiter.wait(for: [hittable], timeout: 10), .completed)
        row.tap()
        let current = app.staticTexts["browserCurrent"]
        let changed = XCTNSPredicateExpectation(predicate: NSPredicate(format: "label == %@", "02 Walnut Lead"), object: current)
        XCTAssertEqual(XCTWaiter.wait(for: [changed], timeout: 15), .completed, "Actual AU preset: \(current.label)")
        let loaded = app.staticTexts["presetSelectionStatus"]
        XCTAssertTrue(loaded.waitForExistence(timeout: 10))
        XCTAssertEqual(loaded.label, "Son chargé")
        app.buttons["closePresetBrowser"].tap()
        app.buttons["openPresetBrowser"].tap()
        XCTAssertEqual(app.staticTexts["browserCurrent"].label, "02 Walnut Lead")
        let again = app.textFields["presetSearch"]
        again.tap()
        again.typeText("zzzznomexistant")
        XCTAssertEqual(app.staticTexts["presetCount"].label, "0 / 201 sons")
        XCTAssertTrue(app.staticTexts["presetEmpty"].exists)
    }
    func testPersistentFavoritesAndUserSound() {
        let app = XCUIApplication()
        func openBrowser(reset: Bool) {
            app.launchArguments = ["-MLPresetLibraryTest"] + (reset ? ["-MLResetTestLibrary"] : [])
            app.launchArguments.append("-MLDiagnostics")
            app.launch()
            let verify = app.buttons["verifyAudioUnit"]
            XCTAssertTrue(verify.waitForExistence(timeout: 20))
            verify.tap()
            let reg = app.staticTexts["registrationStatus"]
            let registration = XCTNSPredicateExpectation(predicate: NSPredicate(format: "label == %@", "PASS AUv3 registration"), object: reg)
            XCTAssertEqual(XCTWaiter.wait(for: [registration], timeout: 45), .completed, reg.label)
            app.buttons["openPresetBrowser"].tap()
            XCTAssertTrue(app.staticTexts["presetCount"].waitForExistence(timeout: 15))
        }
        openBrowser(reset: true)
        let search = app.textFields["presetSearch"]
        search.tap(); search.typeText("Walnut Lead")
        app.buttons["finishPresetSearch"].tap()
        let row = app.buttons["factoryPreset_2"]
        XCTAssertTrue(row.waitForExistence(timeout: 10)); row.tap()
        XCTAssertEqual(app.staticTexts["browserCurrent"].label, "02 Walnut Lead")
        app.buttons["favoritePreset_2"].tap()
        app.buttons["favoritesMode"].tap()
        XCTAssertEqual(app.staticTexts["presetCount"].label, "1 / 201 sons")
        app.buttons["saveUserSound"].tap()
        let alert = app.alerts["Enregistrer le son"]
        XCTAssertTrue(alert.waitForExistence(timeout: 10))
        alert.textFields.firstMatch.typeText("CI Walnut Custom")
        alert.buttons["Enregistrer"].tap()
        let saved = app.staticTexts["presetSelectionStatus"]
        let count = app.staticTexts["presetCount"]
        let savedPredicate = XCTNSPredicateExpectation(predicate: NSPredicate(format:"label == %@", "Son utilisateur enregistré"), object:saved)
        XCTAssertEqual(XCTWaiter.wait(for:[savedPredicate],timeout:10),.completed,saved.label)
        let countPredicate = XCTNSPredicateExpectation(predicate:NSPredicate(format:"label == %@", "1 sons utilisateur"),object:count)
        XCTAssertEqual(XCTWaiter.wait(for:[countPredicate],timeout:10),.completed,count.label)
        XCTAssertEqual(count.label,"1 sons utilisateur")
        XCTAssertTrue(app.buttons["userPreset_CI Walnut Custom"].waitForExistence(timeout:10))
        app.terminate()
        openBrowser(reset: false)
        app.buttons["favoritesMode"].tap()
        XCTAssertEqual(app.staticTexts["presetCount"].label, "1 / 201 sons")
        XCTAssertTrue(app.buttons["factoryPreset_2"].exists)
        app.buttons["userMode"].tap()
        let custom = app.buttons["userPreset_CI Walnut Custom"]
        XCTAssertTrue(custom.waitForExistence(timeout: 10)); custom.tap()
        XCTAssertEqual(app.staticTexts["browserCurrent"].label, "CI Walnut Custom")
        XCTAssertEqual(app.staticTexts["presetSelectionStatus"].label, "Son utilisateur chargé")
    }
    func testPresetComparisonABAndCopy() {
        let app = XCUIApplication()
        app.launchArguments.append("-MLDiagnostics")
        app.launch()
        let verify = app.buttons["verifyAudioUnit"]
        XCTAssertTrue(verify.waitForExistence(timeout: 20)); verify.tap()
        let reg = app.staticTexts["registrationStatus"]
        let registration = XCTNSPredicateExpectation(predicate: NSPredicate(format: "label == %@", "PASS AUv3 registration"), object: reg)
        XCTAssertEqual(XCTWaiter.wait(for: [registration], timeout: 45), .completed, reg.label)
        app.buttons["openPresetBrowser"].tap()
        let current = app.staticTexts["browserCurrent"]
        XCTAssertTrue(current.waitForExistence(timeout: 15))
        func select(_ term: String, _ id: Int, _ name: String) {
            let search = app.textFields["presetSearch"]
            search.tap()
            if let value = search.value as? String, value != "Rechercher un son", !value.isEmpty {
                search.typeText(String(repeating: XCUIKeyboardKey.delete.rawValue, count: value.count))
            }
            search.typeText(term)
            app.buttons["finishPresetSearch"].tap()
            let row = app.buttons["factoryPreset_\(id)"]
            XCTAssertTrue(row.waitForExistence(timeout: 10)); row.tap()
            XCTAssertEqual(current.label, name)
        }
        select("Walnut Lead", 2, "02 Walnut Lead")
        app.buttons["compare_B"].tap()
        XCTAssertEqual(app.staticTexts["compareActive"].label, "Mémoire B")
        XCTAssertEqual(current.label, "02 Walnut Lead")
        select("Copper Funk", 3, "03 Copper Funk")
        app.buttons["compare_A"].tap()
        XCTAssertEqual(current.label, "02 Walnut Lead")
        app.buttons["compare_B"].tap()
        XCTAssertEqual(current.label, "03 Copper Funk")
        app.buttons["compareCopy"].tap()
        XCTAssertEqual(app.staticTexts["presetSelectionStatus"].label, "Mémoire copiée")
        app.buttons["compare_A"].tap()
        XCTAssertEqual(current.label, "03 Copper Funk")
        app.buttons["closePresetBrowser"].tap()
        app.buttons["openPresetBrowser"].tap()
        XCTAssertEqual(app.staticTexts["browserCurrent"].label, "03 Copper Funk")
        XCTAssertEqual(app.staticTexts["compareActive"].label, "Mémoire A")
        app.buttons["compare_B"].tap()
        XCTAssertEqual(app.staticTexts["browserCurrent"].label, "03 Copper Funk")
    }
    func testProjectABRecallAfterRelaunch() {
        let app = XCUIApplication()
        app.launchArguments = ["-MLProjectTest", "-MLResetTestProject"]
        func register() {
            app.launchArguments.append("-MLDiagnostics")
            app.launch()
            let verify = app.buttons["verifyAudioUnit"]
            XCTAssertTrue(verify.waitForExistence(timeout: 20)); verify.tap()
            let reg = app.staticTexts["registrationStatus"]
            let registration = XCTNSPredicateExpectation(predicate: NSPredicate(format: "label == %@", "PASS AUv3 registration"), object: reg)
            XCTAssertEqual(XCTWaiter.wait(for: [registration], timeout: 45), .completed, reg.label)
        }
        register()
        app.buttons["openPresetBrowser"].tap()
        let current = app.staticTexts["browserCurrent"]
        XCTAssertTrue(current.waitForExistence(timeout: 15))
        func select(_ term: String, _ id: Int, _ name: String) {
            let search = app.textFields["presetSearch"]
            search.tap()
            if let value = search.value as? String, value != "Rechercher un son", !value.isEmpty {
                search.typeText(String(repeating: XCUIKeyboardKey.delete.rawValue, count: value.count))
            }
            search.typeText(term)
            app.buttons["finishPresetSearch"].tap()
            let row = app.buttons["factoryPreset_\(id)"]
            XCTAssertTrue(row.waitForExistence(timeout: 10)); row.tap()
            XCTAssertEqual(current.label, name)
        }
        select("Walnut Lead", 2, "02 Walnut Lead")
        let b = app.buttons["compare_B"]
        XCTAssertTrue(b.waitForExistence(timeout: 10))
        XCTAssertEqual(XCTWaiter.wait(for: [XCTNSPredicateExpectation(predicate: NSPredicate(format: "hittable == true AND enabled == true"), object: b)], timeout: 10), .completed)
        b.tap()
        let active = app.staticTexts["compareActive"]
        XCTAssertEqual(XCTWaiter.wait(for: [XCTNSPredicateExpectation(predicate: NSPredicate(format: "label == %@", "Mémoire B"), object: active)], timeout: 10), .completed, active.label)
        XCTAssertEqual(app.staticTexts["presetSelectionStatus"].label, "Mémoire B chargée")
        select("Copper Funk", 3, "03 Copper Funk")
        XCTAssertEqual(active.label, "Mémoire B")
        app.buttons["closePresetBrowser"].tap()
        app.buttons["saveLocalProject"].tap()
        XCTAssertEqual(app.staticTexts["projectStatus"].label, "Projet enregistré")
        app.terminate()
        app.launchArguments = ["-MLProjectTest"]
        register()
        app.buttons["restoreLocalProject"].tap()
        XCTAssertEqual(app.staticTexts["projectStatus"].label, "Projet restauré")
        app.buttons["openPresetBrowser"].tap()
        XCTAssertTrue(current.waitForExistence(timeout: 15))
        XCTAssertEqual(XCTWaiter.wait(for: [XCTNSPredicateExpectation(predicate: NSPredicate(format: "label == %@", "Mémoire B"), object: app.staticTexts["compareActive"])], timeout: 10), .completed)
        XCTAssertEqual(current.label, "03 Copper Funk")
        app.buttons["compare_A"].tap()
        XCTAssertEqual(current.label, "02 Walnut Lead")
        app.buttons["compare_B"].tap()
        XCTAssertEqual(current.label, "03 Copper Funk")
    }
    func testStandaloneControlsAvailable() {
        let app = XCUIApplication()
        app.launchArguments.append("-MLDiagnostics")
        app.launch()
        let verify = app.buttons["verifyAudioUnit"]
        XCTAssertTrue(verify.waitForExistence(timeout: 20)); verify.tap()
        let reg = app.staticTexts["registrationStatus"]
        XCTAssertEqual(XCTWaiter.wait(for: [XCTNSPredicateExpectation(predicate: NSPredicate(format: "label == %@", "PASS AUv3 registration"), object: reg)], timeout: 45), .completed, reg.label)
        app.buttons["openStandalone"].tap()
        XCTAssertTrue(app.buttons["standaloneStart"].waitForExistence(timeout: 15))
        XCTAssertEqual(app.staticTexts["standaloneAudioStatus"].label, "Audio arrêté")
        XCTAssertTrue(app.buttons["closeStandalone"].exists)
        app.buttons["standaloneBrowser"].tap()
        XCTAssertTrue(app.staticTexts["browserCurrent"].waitForExistence(timeout: 10))
        app.buttons["closePresetBrowser"].tap()
        XCTAssertTrue(app.buttons["standaloneMIDI"].waitForExistence(timeout: 10))
        app.buttons["standaloneMIDI"].tap()
        XCTAssertTrue(app.switches["midiInputEnabled"].waitForExistence(timeout: 10))
        XCTAssertEqual(app.staticTexts["externalMIDIStatus"].label, "MIDI désactivé")
        app.buttons["closeMIDISettings"].tap()
        app.buttons["standaloneSettings"].tap()
        XCTAssertTrue(app.buttons["closeInstrumentSettings"].waitForExistence(timeout:10))
        XCTAssertTrue(app.buttons["audioRate"].exists)
        XCTAssertTrue(app.buttons["audioBuffer"].exists)
        XCTAssertTrue(app.switches["autoKeyboard"].exists)
        app.buttons["closeInstrumentSettings"].tap()
        let keyboard = app.buttons["standaloneKeyboardToggle"]
        XCTAssertTrue(keyboard.waitForExistence(timeout:10))
        keyboard.tap()
        XCTAssertTrue(app.buttons["OCT +"].waitForExistence(timeout:10))
        keyboard.tap()
        for page in ["LABO","MODULATION","ARPÉGIATEUR","EFFETS","PRINCIPAL"] {
            let button = app.buttons["synthPage_\(page)"]
            if !button.isHittable { app.swipeLeft() }
            XCTAssertTrue(button.waitForExistence(timeout: 10), page)
            button.tap()
            XCTAssertTrue(app.staticTexts[page].exists, page)
        }
        app.buttons["closeStandalone"].tap()
        XCTAssertTrue(app.buttons["openStandalone"].waitForExistence(timeout: 10))
    }
    func testNativeAUViewController() {
        let app=XCUIApplication()
        app.launchArguments.append("-MLDiagnostics")
        app.launch()
        let verify=app.buttons["verifyAudioUnit"]
        XCTAssertTrue(verify.waitForExistence(timeout:20));verify.tap()
        let reg=app.staticTexts["registrationStatus"]
        XCTAssertEqual(XCTWaiter.wait(for:[XCTNSPredicateExpectation(predicate:NSPredicate(format:"label == %@","PASS AUv3 registration"),object:reg)],timeout:45),.completed,reg.label)
        app.buttons["requestNativeEditor"].tap()
        XCTAssertTrue(app.buttons["closeNativeEditor"].waitForExistence(timeout:25))
        app.buttons["closeNativeEditor"].tap()
        XCTAssertTrue(app.staticTexts["nativeEditorStatus"].waitForExistence(timeout:10))
        XCTAssertEqual(app.staticTexts["nativeEditorStatus"].label,"PASS native AUv3 editor")
    }

    func testCommercialLaunchOpensInstrumentWithoutDiagnostics() {
        let app=XCUIApplication()
        app.launch()
        XCTAssertTrue(app.buttons["standaloneStart"].waitForExistence(timeout:50))
        XCTAssertEqual(app.staticTexts["standaloneAudioStatus"].label,"Audio arrêté")
        app.buttons["closeStandalone"].tap()
        XCTAssertTrue(app.buttons["launchPlay"].waitForExistence(timeout:10))
        XCTAssertFalse(app.buttons["verifyAudioUnit"].exists)
        app.buttons["launchPlay"].tap()
        XCTAssertTrue(app.buttons["standaloneStart"].waitForExistence(timeout:10))
    }

}
