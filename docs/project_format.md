## Project JSON Format

```json5
{
  name: "project name",
  dateCreated: "2026-12-30T18:58:00Z", //iso8601 utc
  dateEdited: "2026-12-30T18:58:00Z", //iso8601 utc
  //all other file paths are relative to this one
  //and it's expected that the project json is at /project_data.json
  location: "/Users/guy/Desktop/project", 
  files: [
    {
      name: "cube primitive",
      fileName: "cube.obj",
      type: "obj"
    }
  ],
  data: [
    {
      type: 0 //type is an id, they are defined in project namespace
      //depending on type different data can follow
    }
  ]
}
```

## Data Formats

**KV_CLEAR_OPTIONS _(0)_**

```json5
{
  type: 0,
  r: 255,
  g: 255,
  b: 255
}
```