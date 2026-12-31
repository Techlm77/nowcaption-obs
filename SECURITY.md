# Security

## Which version is supported

The [newest release](https://github.com/Techlm77/nowcaption-obs/releases/latest). Fixes go into a new release, not
into older ones, so please check that the problem is still there in the newest version.

## Report a problem privately

Please don't open a public issue for a security problem. Instead:

1. Open this repository's **Security** tab and choose **Report a vulnerability**
   ([direct link](https://github.com/Techlm77/nowcaption-obs/security/advisories/new)).
2. Say which versions of NowCaption for OBS and OBS Studio you have, your operating system, what someone could do
   with the problem, and the steps to show it.

Only you and the maintainer can see the report.

No GitHub account? Email [techlm77@nowcaption.co.uk](mailto:techlm77@nowcaption.co.uk) with "Security" in the subject.

## What happens next

NowCaption for OBS is maintained by one person. You can usually expect a first reply within a week. If the problem is
confirmed, I'll fix it in a new release, keep you up to date in the report, and publish an advisory once the fix is
out, with credit to you if you'd like it.

## What counts

- The plugin's own code.
- What is built into it, such as the speech engine (sherpa-onnx and ONNX Runtime).
- Its packages, and how it downloads and checks languages.

## What doesn't

- Wrong or missing words, crashes with no security effect, and other bugs:
  [open an issue](https://github.com/Techlm77/nowcaption-obs/issues).
- Problems in OBS Studio itself, in other plugins or in your system's own libraries: please tell those projects.
- Anything that needs someone to control your user account already.
- Forks, and copies from other places.

The [desktop app](https://github.com/Techlm77/NowCaption/security) and the
[web version](https://github.com/Techlm77/nowcaption-web/security) take reports in their own repositories.
