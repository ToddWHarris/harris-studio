# Autosave and recovering unsaved changes

Harris Studio saves a hidden backup of your unsaved changes while you work, so a power cut or an unexpected close loses as little as possible.

## How often

The backup is written every **2 minutes** while a score has unsaved changes (MuseScore uses 5). You can change this in **Preferences > General > Auto-save**.

## Where the backup is kept

The backup sits next to your score with `.autosave` added to the name. For example, `My Song.mscz` gets `My Song.mscz.autosave`. This works the same for a score saved as one `.mscz` file and for a score kept as an unpacked folder.

When you save the score, or close it and choose not to save, the backup is removed.

## Getting your changes back

Open the score the normal way. If a backup of unsaved changes is there, Harris Studio opens the backup instead, so your last changes are back, and the score is marked as not saved yet. Look it over, then choose **File > Save** to keep it.

## If the backup cannot be read

Harris Studio never refuses to open a score because of a damaged backup. It opens the last saved version of the score and shows the message **Unsaved changes could not be recovered**, with the place where the backup was kept. The backup is not deleted. It is renamed with `-unreadable-` and the date and time added, so it can be looked at later.

## If a file is damaged

If a score itself cannot be read, Harris Studio says so and leaves the file unchanged. **Show details** tells what could not be read. Nothing opens a web page.
