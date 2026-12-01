/*  Stages split the application states. Game forwards update/render to the current one.
	Intro (menu) -> Help -> Loading -> Play -> End -> back to Intro or retry.
*/
#pragma once

enum eStageId { STAGE_INTRO, STAGE_HELP, STAGE_LOADING, STAGE_PLAY, STAGE_END, STAGE_COUNT };

class Camera;

class Stage
{
public:
	float time_in_stage = 0.0f;

	virtual ~Stage() {}
	virtual void onEnter() {}
	virtual void update(float dt) = 0;
	virtual void render() = 0;
};

class IntroStage : public Stage
{
public:
	void onEnter() override;
	void update(float dt) override;
	void render() override;
};

class HelpStage : public Stage
{
public:
	void onEnter() override;
	void update(float dt) override;
	void render() override;
};

class LoadingStage : public Stage
{
public:
	int frames = 0;
	void onEnter() override;
	void update(float dt) override;
	void render() override;
};

class PlayStage : public Stage
{
public:
	float banner_timer = 0.0f;	//"BLOCK N" intro, gameplay frozen
	float caught_timer = 0.0f;	//freeze after being caught
	float exit_timer = 0.0f;	//freeze after reaching the exit

	void onEnter() override;
	void update(float dt) override;
	void render() override;

private:
	void startLevel(int index);
	void renderHUD();
};

class EndStage : public Stage
{
public:
	bool won = false;
	void onEnter() override;
	void update(float dt) override;
	void render() override;
};

//orbiting camera over the level, used as animated background for the menus
void renderMenuBackground(Camera* camera, float time);
