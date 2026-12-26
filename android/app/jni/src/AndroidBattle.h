/*
Copyright (c) 2026 by John Ralph P. Bone

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.

Endless Sky is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE.  See the GNU General Public License for more details.
*/

#pragma once

#include <SDL2/SDL.h>
#include <jni.h>

#include <string>

/**
 * Talks to ESActivity about the battle that is fought when the player boards a ship.
 */
class AndroidBattle
{
public:
	AndroidBattle()
	{
		m_env = (JNIEnv*)SDL_AndroidGetJNIEnv();
		m_env->PushLocalFrame(16);
		m_activity = (jobject)SDL_AndroidGetActivity();
		m_class = m_env->GetObjectClass(m_activity);
	}

	~AndroidBattle()
	{
		m_env->PopLocalFrame(nullptr);
	}

	AndroidBattle(const AndroidBattle &) = delete;
	AndroidBattle &operator=(const AndroidBattle &) = delete;

	/// Check if this kind of ship has rooms to fight in.
	bool HasShip(const std::string &model)
	{
		jmethodID hasBattle = Method("hasBattle", "(Ljava/lang/String;)Z");
		if (!hasBattle)
			return false;
		bool result = m_env->CallBooleanMethod(m_activity, hasBattle, m_env->NewStringUTF(model.c_str()));
		return !Failed() && result;
	}

	/// Open the battle. This returns at once.
	void Start(const std::string &request)
	{
		jmethodID startBattle = Method("startBattle", "(Ljava/lang/String;)V");
		if (!startBattle)
			return;
		m_env->CallVoidMethod(m_activity, startBattle, m_env->NewStringUTF(request.c_str()));
		Failed();
	}

	/// The result of the battle, or an empty string if it is not over yet.
	std::string Poll()
	{
		jmethodID pollBattle = Method("pollBattle", "()Ljava/lang/String;");
		if (!pollBattle)
			return "";
		jstring text = (jstring)m_env->CallObjectMethod(m_activity, pollBattle);
		if (Failed() || !text)
			return "";
		const char *characters = m_env->GetStringUTFChars(text, nullptr);
		std::string result = characters ? characters : "";
		if (characters)
			m_env->ReleaseStringUTFChars(text, characters);
		return result;
	}

	/// Forget the battle.
	void Cancel()
	{
		jmethodID cancelBattle = Method("cancelBattle", "()V");
		if (!cancelBattle)
			return;
		m_env->CallVoidMethod(m_activity, cancelBattle);
		Failed();
	}

private:
	jmethodID Method(const char *name, const char *signature)
	{
		jmethodID method = m_env->GetMethodID(m_class, name, signature);
		return Failed() ? nullptr : method;
	}

	// A java exception that nobody handles would close the game.
	bool Failed()
	{
		if (!m_env->ExceptionCheck())
			return false;
		m_env->ExceptionDescribe();
		m_env->ExceptionClear();
		return true;
	}

private:
	JNIEnv *m_env = nullptr;
	jobject m_activity = nullptr;
	jclass m_class = nullptr;
};
