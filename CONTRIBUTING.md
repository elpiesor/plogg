# Introduction

Thank you for considering contributing to plogg.
It's people like you that make plogg such a great tool.

Following these guidelines helps to communicate that you respect 
the time of the developers managing and developing this open source project.
In return, they should reciprocate that respect in addressing your issue,
assessing changes, and helping you finalize your pull requests.

There are many ways to contribute, from writing tutorials or blog posts,
improving the documentation, submitting bug reports and feature requests
to writing code which can be incorporated into plogg itself.

# Ground Rules

 * Keep pull requests and issues as small as possible, preferably one new feature or bug description per request.
 * Make sure every change builds and works on Linux. plogg is built and tested on Linux only.
 * Create issues for any major changes and enhancements that you wish to make. Discuss things transparently and get community feedback.
 * Be welcoming to newcomers and encourage diverse new contributors from all backgrounds.
  See the [Code of Conduct](CODE_OF_CONDUCT.md).

# How to suggest a feature or enhancement

plogg is intended to be a log *viewing* tool with additional features that help
navigate through text files, extract information and reconstruct chain of events.

If you find yourself wishing for a feature that doesn't exist in plogg,
you are probably not alone. There are bound to be others out there with similar needs.
Open an issue on GitHub which describes the feature you would like to see,
why you need it, and how it should work. Many features can also be written as a
[Python plugin](README.md#python-plugins), without changing the program itself.

# How to report a bug

If you find a security vulnerability, do **NOT** open an issue. 

In order to determine whether you are dealing with a security issue, ask yourself these two questions:
 * Can I access something that's not mine, or something I shouldn't have access to?
 * Can I disable something for other people?

 If the answer to either of those two questions are "yes", then you're probably dealing with a security issue.
 Note that even if you answer "no" to both questions, you may still be dealing with a security issue,
 so if you're unsure, report it privately as described in the [Security Policy](SECURITY.md).

When filing an issue, make sure to answer these five questions:

1. What version of plogg are you using (version is listed in window title and about dialog)?
1. What operating system are you using?
1. What did you do?
1. What did you expect to see?
1. What did you see instead?

General questions do not need to follow this checklist. 
Feel free to ask anything about using, developing or distributing plogg. Such questions often
help to improve project documentation.

# Documentation

plogg has many features and a plugin API. Any time spent fixing
typos or clarifying sections in the documentation is greatly appreciated.
The documentation is in [DOCUMENTATION.md](DOCUMENTATION.md).

# How to contribute code

Unsure where to begin contributing to plogg?
You can start by looking through the [open issues](https://github.com/elpiesor/klogg/issues).

Working on your first Pull Request? You can learn how from this free series, [How to Contribute to an Open Source Project on GitHub](https://egghead.io/series/how-to-contribute-to-an-open-source-project-on-github).

At this point, you're ready to make your changes! Feel free to ask for help; everyone is a beginner at first :smile_cat:

For something that is bigger than a ten line fix:

1. Create an issue to discuss you idea. It's generally best if you get confirmation
 of your bug fix or approval for your feature
 request this way before starting to code.
1. Create your own fork of the code
1. Do the changes in your fork
1. If you like the change and think the project could use it:
    * Be sure you have followed the code style for the project (.clang-format file is provided)
    * Note the [Code of Conduct](CODE_OF_CONDUCT.md).
    * Create a pull request

## Commit message format
If possible commit message should be like `prefix: message`, where prefix is one of
```
  feat = 'Features',
  fix = 'Bug Fixes',
  docs = 'Documentation',
  style = 'Styles',
  refactor = 'Code Refactoring',
  perf = 'Performance Improvements',
  test = 'Tests',
  build = 'Builds',
  ci = 'Continuous Integration',
  chore = 'Chores',
  revert = 'Reverts',
  tr = 'Translations'
```
    