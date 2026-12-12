#include "navigation_policy.h"

#include <QTest>
#include <QUrl>

class NavigationPolicyTest : public QObject {
    Q_OBJECT

private slots:
    void protonHttpsStaysInside();
    void otherWebAndMailLinksLeaveTheApp();
    void deceptiveHostsLeaveTheApp();
    void unsafeSchemesAreDenied();
    void blankPopupBootstrapIsNarrow();
};

void NavigationPolicyTest::protonHttpsStaysInside() {
    QCOMPARE(classifyTopLevel(QUrl("https://drive.proton.me/")), NavigationDecision::Internal);
    QCOMPARE(classifyTopLevel(QUrl("https://docs.proton.me/doc")), NavigationDecision::Internal);
    QCOMPARE(classifyTopLevel(QUrl("https://proton.me/")), NavigationDecision::Internal);
    QCOMPARE(classifyTopLevel(QUrl("https://DRIVE.PROTON.ME/")), NavigationDecision::Internal);
}

void NavigationPolicyTest::otherWebAndMailLinksLeaveTheApp() {
    QCOMPARE(classifyTopLevel(QUrl("http://drive.proton.me/")), NavigationDecision::External);
    QCOMPARE(classifyTopLevel(QUrl("https://example.org/")), NavigationDecision::External);
    QCOMPARE(classifyTopLevel(QUrl("mailto:friend@example.org")), NavigationDecision::External);
}

void NavigationPolicyTest::deceptiveHostsLeaveTheApp() {
    QCOMPARE(classifyTopLevel(QUrl("https://proton.me.evil.example/")), NavigationDecision::External);
    QCOMPARE(classifyTopLevel(QUrl("https://evilproton.me/")), NavigationDecision::External);
    QCOMPARE(classifyTopLevel(QUrl("https://proton.me@evil.example/")), NavigationDecision::External);
}

void NavigationPolicyTest::unsafeSchemesAreDenied() {
    QCOMPARE(classifyTopLevel(QUrl("file:///etc/passwd")), NavigationDecision::Deny);
    QCOMPARE(classifyTopLevel(QUrl("javascript:alert(1)")), NavigationDecision::Deny);
    QCOMPARE(classifyTopLevel(QUrl("ftp://example.org/file")), NavigationDecision::Deny);
    QCOMPARE(classifyTopLevel(QUrl("blob:https://drive.proton.me/123")), NavigationDecision::Deny);
    QCOMPARE(classifyTopLevel(QUrl("data:text/html,hello")), NavigationDecision::Deny);
}

void NavigationPolicyTest::blankPopupBootstrapIsNarrow() {
    QCOMPARE(classifyTopLevel(QUrl("about:blank")), NavigationDecision::Deny);
    QCOMPARE(classifyTopLevel(QUrl("about:blank"), true), NavigationDecision::Internal);
    QCOMPARE(classifyTopLevel(QUrl("about:config"), true), NavigationDecision::Deny);
}

QTEST_GUILESS_MAIN(NavigationPolicyTest)
#include "test_navigation_policy.moc"
