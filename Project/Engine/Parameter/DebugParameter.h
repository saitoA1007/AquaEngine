#pragma once
#include <string>
#include <vector>
#include <memory>
#include "Parameter/GameParamEditor.h"

namespace GameEngine {

    // 前方宣言
    class WorldTransform;
    class Sprite;
    class Text;

	/// <summary>
	/// 変数をGameParamEditorに登録し、エディタで変更した値を反映するクラス
	/// </summary>
	class DebugParameter {
	public:
		/// <summary>
		/// パラメータを登録するルートグループの名前を設定する
		/// </summary>
		/// <param name="rootGroupName">ルートグループの名前</param>
		DebugParameter(const std::string& rootGroupName);

        /// <summary>
        /// パラメータの管理機能を設定する
        /// </summary>
        /// <param name="gameParamEditor">パラメータの管理機能</param>
        static void StaticInitialize(GameParamEditor* gameParamEditor) {
            sGameParamEditor = gameParamEditor;
        }

		/// <summary>
		/// 変数をパラメータとして登録する。同じグループとキーがある場合は登録し直す
		/// </summary>
		/// <param name="key">項目の名前</param>
		/// <param name="valueRef">登録する変数</param>
		/// <param name="priority">表示の優先順位</param>
		/// <param name="subGroupName">サブグループ名。空の場合はルートグループに登録する</param>
		template<typename T>
        void Register(const std::string& key, T& valueRef, int priority = INT_MAX,const std::string& subGroupName = "") {
            std::string path;
            if (subGroupName.empty()) {
                path = rootGroupName_;
            } else {
                path = rootGroupName_ + "/" + subGroupName;
            }

            // すでに同じグループ・同じキーが登録されているか検索
            auto it = std::find_if(bindings_.begin(), bindings_.end(), [&](const std::unique_ptr<IParamBinding>& b) {
                return b->GetGroupName() == path && b->GetKeyName() == key;
                });
            if (it != bindings_.end()) {
                // GameParamEditor側から古い値を一度削除
                (*it)->Remove();
                // 自身の bindings_ からも古いバインディングを削除・解放
                bindings_.erase(it);
            }

            // 値を登録する
            sGameParamEditor->AddItem(path, key, valueRef, priority);

            // 登録されたデータのポインタを取得する
            GameParamEditor::Item* itemPtr = sGameParamEditor->FindItemMutable(path, key);

            // 値を保持
            bindings_.push_back(std::make_unique<ParamBinding<T>>(path, subGroupName, key, valueRef, itemPtr));
        }

        /// <summary>
        /// WorldTransformの拡縮、回転、位置をまとめて登録する
        /// </summary>
        /// <param name="worldName">項目の名前</param>
        /// <param name="world">登録するWorldTransform</param>
        /// <param name="subGroupName">サブグループ名。空の場合はルートグループに登録する</param>
        void RegisterWorld(const std::string& worldName, WorldTransform& world, const std::string& subGroupName = "");

        /// <summary>
        /// Spriteの拡縮、回転、位置、大きさ、色などをまとめて登録する
        /// </summary>
        /// <param name="spriteName">項目の名前</param>
        /// <param name="sprite">登録するSprite</param>
        /// <param name="subGroupName">サブグループ名。空の場合はルートグループに登録する</param>
        void RegisterSprite(const std::string& spriteName, Sprite& sprite,const std::string& subGroupName = "");

        /// <summary>
        /// Textの拡縮、回転、位置、色などをまとめて登録する
        /// </summary>
        /// <param name="textName">項目の名前</param>
        /// <param name="text">登録するText</param>
        /// <param name="subGroupName">サブグループ名。空の場合はルートグループに登録する</param>
        void RegisterText(const std::string& textName, Text& text, const std::string& subGroupName = "");

        // 値を適応する
        void Apply();

        // 指定したグループの値だけを適応する
        void ApplyGroup(const std::string& subGroupName = "");

        // 値が変更された時だけ適応する
        bool ApplyIfDirty();

        // 登録を解除する
        void RemoveItem(const std::string& key, const std::string& subGroupName = "");
        void RemoveGroup(const std::string& subGroupName = "");

	private:
        // 基底クラス
        struct IParamBinding {
        public:
            virtual ~IParamBinding() = default;

            /// <summary>
            /// 管理している値を登録した変数に反映する
            /// </summary>
            virtual void Apply() = 0;

            /// <summary>
            /// 値が変更されたかを取得する。ClearDirtyで変更フラグをクリアする
            /// </summary>
            /// <returns>変更されていればtrue</returns>
            virtual bool IsDirty() const = 0;
            virtual void ClearDirty() = 0;

            /// <summary>
            /// パラメータの登録を解除する
            /// </summary>
            virtual void Remove() = 0;

            /// <summary>
            /// 登録先のグループ名を取得
            /// </summary>
            virtual std::string GetGroupName() const = 0;

            /// <summary>
            /// 登録したキーの名前を取得
            /// </summary>
            virtual std::string GetKeyName() const = 0;
        };

        // 型ごとに実装
        template<typename T>
        struct ParamBinding : IParamBinding {
            std::string groupName;
            std::string subGroupName;
            std::string key;
            T& valueRef;
            GameParamEditor::Item* cachedItem;

            /// <summary>
            /// 登録先のグループ名とキー、変数の参照、項目の参照先を受け取る
            /// </summary>
            /// <param name="group">登録先のグループ名</param>
            /// <param name="subGroup">登録先のサブグループ名</param>
            /// <param name="k">項目の名前</param>
            /// <param name="ref">反映先の変数</param>
            /// <param name="item">登録した項目</param>
            ParamBinding(const std::string& group,const std::string& subGroup, const std::string& k, T& ref, GameParamEditor::Item* item)
                : groupName(group), subGroupName(subGroup), key(k), valueRef(ref), cachedItem(item) {
            }

            /// <summary>
            /// 管理している値を登録した変数に反映する
            /// </summary>
            void Apply() override {
                if (cachedItem) {
                    valueRef = std::get<T>(cachedItem->value);
                }
            }

            /// <summary>
            /// 値が変更されたかを取得する。ClearDirtyで変更フラグをクリアする
            /// </summary>
            /// <returns>変更されていればtrue</returns>
            bool IsDirty() const override {
                return cachedItem ? cachedItem->isDirty : false;
            }

            void ClearDirty() override {
                if (cachedItem) {
                    cachedItem->isDirty = false;
                }
            }

            /// <summary>
            /// パラメータの登録を解除する
            /// </summary>
            void Remove() override {
                sGameParamEditor->RemoveItem(groupName, key);
            }

            /// <summary>
            /// 登録先のグループ名を取得
            /// </summary>
            std::string GetGroupName() const override { return groupName; }

            /// <summary>
            /// 登録したキーの名前を取得
            /// </summary>
            std::string GetKeyName() const override { return key; }
        };

    private:
        static GameParamEditor* sGameParamEditor;
        std::string rootGroupName_;
        std::vector<std::unique_ptr<IParamBinding>> bindings_;
	};
}

