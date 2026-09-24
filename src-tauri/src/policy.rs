//! Navigation policy. Pure functions so they can be unit tested without a webview.

use url::Url;

/// Hosts (and their subdomains) that may load inside the app over HTTPS.
/// Covers drive/docs/sheets/account/etc. under proton.me.
pub const TRUSTED_HOSTS: &[&str] = &["proton.me"];

/// Schemes that may be handed to the system's default handler.
pub const EXTERNAL_SCHEMES: &[&str] = &["https", "http", "mailto"];

#[derive(Debug, PartialEq, Eq, Clone, Copy)]
pub enum Decision {
    /// Load inside the application.
    Internal,
    /// Hand off to the system browser / mail client.
    External,
    /// Refuse silently.
    Deny,
}

pub fn host_matches(host: &str, rule: &str) -> bool {
    let host = host.trim_end_matches('.').to_ascii_lowercase();
    let rule = rule.trim_start_matches('.').to_ascii_lowercase();
    !host.is_empty() && !rule.is_empty() && (host == rule || host.ends_with(&format!(".{rule}")))
}

pub fn is_trusted(url: &Url) -> bool {
    url.scheme() == "https"
        && url
            .host_str()
            .map(|h| TRUSTED_HOSTS.iter().any(|rule| host_matches(h, rule)))
            .unwrap_or(false)
}

/// Decide what to do with a top-level navigation or a new-window request.
pub fn classify(url: &Url) -> Decision {
    // In-page frames and blob/data documents created by the Proton app itself.
    if matches!(url.scheme(), "about" | "blob" | "data") {
        return Decision::Internal;
    }
    if is_trusted(url) {
        return Decision::Internal;
    }
    if EXTERNAL_SCHEMES.contains(&url.scheme()) {
        return Decision::External;
    }
    Decision::Deny
}

#[cfg(test)]
mod tests {
    use super::*;

    fn c(s: &str) -> Decision {
        classify(&Url::parse(s).unwrap())
    }

    #[test]
    fn proton_https_is_internal() {
        assert_eq!(c("https://drive.proton.me/u/0"), Decision::Internal);
        assert_eq!(c("https://docs.proton.me/doc?mode=open"), Decision::Internal);
        assert_eq!(c("https://account.proton.me/login"), Decision::Internal);
        assert_eq!(c("https://proton.me/"), Decision::Internal);
    }

    #[test]
    fn plain_http_proton_is_not_internal() {
        assert_eq!(c("http://drive.proton.me/"), Decision::External);
    }

    #[test]
    fn deceptive_suffixes_are_rejected() {
        assert_eq!(c("https://proton.me.evil.example/"), Decision::External);
        assert_eq!(c("https://evilproton.me/"), Decision::External);
        assert_eq!(c("https://proton.me@evil.example/"), Decision::External);
    }

    #[test]
    fn unsafe_schemes_are_denied() {
        assert_eq!(c("file:///etc/passwd"), Decision::Deny);
        assert_eq!(c("javascript:alert(1)"), Decision::Deny);
        assert_eq!(c("ftp://example.com/"), Decision::Deny);
    }

    #[test]
    fn mail_and_web_links_open_externally() {
        assert_eq!(c("mailto:someone@example.com"), Decision::External);
        assert_eq!(c("https://example.com/"), Decision::External);
    }

    #[test]
    fn internal_documents_stay_in_app() {
        assert_eq!(c("about:blank"), Decision::Internal);
        assert_eq!(c("blob:https://drive.proton.me/1234"), Decision::Internal);
    }
}
